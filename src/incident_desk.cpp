#include "incident_desk.h"

#include "algorithms.h"

#include <algorithm>
#include <limits>
#include <stdexcept>
#include <utility>

bool hasRequiredText(const std::string& text) {
    return text.find_first_not_of(" \t\r\n\f\v") != std::string::npos &&
           text.find('\n') == std::string::npos;
}

IncidentTable::~IncidentTable() {
    for (auto& bucket : buckets_) {
        while (bucket) {
            auto node = std::move(bucket);
            bucket = std::move(node->next);
        }
    }
}

const char* severityName(Severity severity) {
    switch (severity) {
        case Severity::Critical: return "Critical";
        case Severity::High: return "High";
        case Severity::Medium: return "Medium";
        case Severity::Low: return "Low";
    }
    return "Unknown";
}

const char* statusName(Status status) {
    switch (status) {
        case Status::Open: return "Open";
        case Status::InProgress: return "In Progress";
        case Status::Resolved: return "Resolved";
    }
    return "Unknown";
}

IncidentTable::IncidentTable() : buckets_(initialBuckets) {}

Incident& IncidentTable::insert(Incident incident) {
    // Grow before the load factor would pass 0.75. 4 * (n + 1) > 3 * b avoids floating point.
    if (4 * (size_ + 1) > 3 * buckets_.size()) {
        rehash(2 * buckets_.size() + 1);  // 17, 35, 71, 143, ... (doubling keeps inserts amortized O(1))
    }

    // IncidentDesk supplies a new positive ID for each insert.
    auto& bucket = buckets_[static_cast<std::size_t>(incident.id) % buckets_.size()];
    auto node = std::make_unique<Node>();
    node->incident = std::move(incident);
    node->next = std::move(bucket);
    bucket = std::move(node);
    ++size_;
    return bucket->incident;
}

// Moves every existing node into a larger bucket array. Only the links change: each node stays at
// the same memory address, so list pointers to records remain valid. O(n + new bucket count).
void IncidentTable::rehash(std::size_t newBucketCount) {
    std::vector<std::unique_ptr<Node>> newBuckets(newBucketCount);
    for (auto& bucket : buckets_) {
        while (bucket) {
            std::unique_ptr<Node> node = std::move(bucket);
            bucket = std::move(node->next);
            auto& target = newBuckets[static_cast<std::size_t>(node->incident.id) % newBucketCount];
            node->next = std::move(target);
            target = std::move(node);
        }
    }
    buckets_ = std::move(newBuckets);
}

IncidentTable::Node* IncidentTable::findNode(int id) const {
    if (id <= 0) {
        return nullptr;
    }
    Node* node = buckets_[static_cast<std::size_t>(id) % buckets_.size()].get();
    while (node && node->incident.id != id) {
        node = node->next.get();
    }
    return node;
}

Incident* IncidentTable::find(int id) {
    Node* node = findNode(id);
    return node ? &node->incident : nullptr;
}

const Incident* IncidentTable::find(int id) const {
    const Node* node = findNode(id);
    return node ? &node->incident : nullptr;
}

std::vector<const Incident*> IncidentTable::records() const {
    std::vector<const Incident*> incidents;
    for (const auto& bucket : buckets_) {
        for (const Node* node = bucket.get(); node; node = node->next.get()) {
            incidents.push_back(&node->incident);
        }
    }
    return incidents;
}

namespace {

bool precedes(const Incident& first, const Incident& second) {
    if (first.severity != second.severity) {
        return first.severity < second.severity;
    }
    return first.id < second.id;
}

bool validStatus(Status status) {
    return status >= Status::Open && status <= Status::Resolved;
}

}  // namespace

ActiveList::~ActiveList() {
    while (head_) {
        auto node = std::move(head_);
        head_ = std::move(node->next);
    }
}

void ActiveList::insert(std::unique_ptr<Node> node, const Incident& incident) {
    node->incident = &incident;

    // Each link owns the next node. It can be the head or a node's next link.
    auto* link = &head_;
    while (*link && precedes(*(*link)->incident, incident)) {
        link = &(*link)->next;
    }
    node->next = std::move(*link);
    *link = std::move(node);
}

void ActiveList::remove(int id) {
    auto* link = &head_;
    while (*link && (*link)->incident->id != id) {
        link = &(*link)->next;
    }
    if (*link) {
        auto removed = std::move(*link);
        *link = std::move(removed->next);
    }
}

std::vector<const Incident*> ActiveList::records() const {
    std::vector<const Incident*> incidents;
    for (const Node* node = head_.get(); node; node = node->next.get()) {
        incidents.push_back(node->incident);
    }
    return incidents;
}

UndoStack::~UndoStack() {
    while (top_) {
        pop();
    }
}

void UndoStack::push(std::unique_ptr<Entry> entry) {
    entry->next = std::move(top_);
    top_ = std::move(entry);
}

const UndoStack::Entry* UndoStack::top() const {
    return top_.get();
}

void UndoStack::pop() {
    if (top_) {
        auto entry = std::move(top_);
        top_ = std::move(entry->next);
    }
}

IncidentDesk::IncidentDesk(std::vector<Incident> incidents) {
    mergeSort(incidents, [](const Incident& first, const Incident& second) {
        return first.id < second.id;
    });
    for (Incident& incident : incidents) {
        storeRecord(std::move(incident));
    }
}

const Incident& IncidentDesk::add(std::string title, std::string device, Severity severity,
                                  std::string description) {
    if (lastId_ == std::numeric_limits<int>::max()) {
        throw std::overflow_error("All incident IDs have been used.");
    }

    return storeRecord({lastId_ + 1, std::move(title), std::move(device),
                        severity, Status::Open, std::move(description)});
}

const Incident& IncidentDesk::storeRecord(Incident incident) {
    if (incident.id <= lastId_) {
        throw std::invalid_argument("Duplicate or invalid incident ID: " + std::to_string(incident.id));
    }
    if (incident.severity < Severity::Critical || incident.severity > Severity::Low ||
        !validStatus(incident.status)) {
        throw std::invalid_argument("Invalid severity or status for incident #" + std::to_string(incident.id));
    }
    if (!hasRequiredText(incident.title) || !hasRequiredText(incident.device) ||
        !hasRequiredText(incident.description)) {
        throw std::invalid_argument("Missing or invalid text for incident #" + std::to_string(incident.id));
    }

    // Allocate the list node before publishing an active record in the table.
    std::unique_ptr<ActiveList::Node> node;
    if (incident.status != Status::Resolved) {
        node = std::make_unique<ActiveList::Node>();
    }
    const Incident& stored = records_.insert(std::move(incident));
    if (node) {
        active_.insert(std::move(node), stored);
    }
    devices_.add(stored.device, stored.id);
    lastId_ = stored.id;
    return stored;
}

const Incident* IncidentDesk::find(int id) const {
    return records_.find(id);
}

std::vector<const Incident*> IncidentDesk::activeRecords() const {
    return active_.records();
}

std::vector<const Incident*> IncidentDesk::filterRecords(std::optional<Severity> severity,
                                                         std::optional<Status> status) const {
    auto matches = records_.records();
    matches.erase(std::remove_if(matches.begin(), matches.end(), [severity, status](const Incident* incident) {
        return (severity && incident->severity != *severity) || (status && incident->status != *status);
    }), matches.end());
    mergeSort(matches, [](const Incident* first, const Incident* second) {
        return first->id < second->id;
    });
    return matches;
}

IncidentSummary IncidentDesk::summary() const {
    IncidentSummary counts;
    for (const Incident* incident : records_.records()) {
        ++counts.bySeverity[static_cast<int>(incident->severity) - 1];
        switch (incident->status) {
            case Status::Open: ++counts.open; break;
            case Status::InProgress: ++counts.inProgress; break;
            case Status::Resolved: ++counts.resolved; break;
        }
    }
    counts.hashBuckets = records_.bucketCount();
    counts.loadFactor = records_.loadFactor();
    return counts;
}

std::vector<DeviceIndex::Entry> IncidentDesk::devicesInOrder() const {
    return devices_.inOrder();
}

// The AVL tree finds the device's IDs, and the hash table turns each ID into its record.
std::vector<const Incident*> IncidentDesk::incidentsOnDevice(const std::string& device) const {
    std::vector<const Incident*> incidents;
    if (const std::vector<int>* ids = devices_.find(device)) {
        for (int id : *ids) {
            incidents.push_back(records_.find(id));
        }
    }
    return incidents;
}

StatusChange IncidentDesk::changeStatus(int id, Status status) {
    if (!validStatus(status)) {
        return StatusChange::Invalid;
    }
    Incident* incident = records_.find(id);
    if (!incident) {
        return StatusChange::NotFound;
    }
    if (incident->status == status) {
        return StatusChange::Unchanged;
    }

    auto entry = std::make_unique<UndoStack::Entry>();
    entry->id = id;
    entry->previousStatus = incident->status;
    applyStatus(*incident, status);
    history_.push(std::move(entry));
    return StatusChange::Changed;
}

const Incident* IncidentDesk::undo() {
    const UndoStack::Entry* entry = history_.top();
    if (!entry) {
        return nullptr;
    }

    // Records live for the entire session, so the saved ID is still valid.
    Incident* incident = records_.find(entry->id);
    applyStatus(*incident, entry->previousStatus);
    history_.pop();
    return incident;
}

void IncidentDesk::applyStatus(Incident& incident, Status status) {
    if (status == Status::Resolved) {
        active_.remove(incident.id);
    } else if (incident.status == Status::Resolved) {
        active_.insert(std::make_unique<ActiveList::Node>(), incident);
    }
    incident.status = status;
}
