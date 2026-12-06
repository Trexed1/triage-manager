#include "incident_desk.h"

#include <limits>
#include <stdexcept>
#include <utility>

IncidentTable::~IncidentTable() {
    for (auto& bucket : buckets_) {
        while (bucket) {
            auto node = std::move(bucket);
            bucket = std::move(node->next);
        }
    }
}

Incident& IncidentTable::insert(Incident incident) {
    // IncidentDesk supplies a new positive ID for each insert.
    auto& bucket = buckets_[incident.id % bucketCount];
    auto node = std::make_unique<Node>();
    node->incident = std::move(incident);
    node->next = std::move(bucket);
    bucket = std::move(node);
    return bucket->incident;
}

IncidentTable::Node* IncidentTable::findNode(int id) const {
    if (id <= 0) {
        return nullptr;
    }
    Node* node = buckets_[id % bucketCount].get();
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

namespace {

bool precedes(const Incident& first, const Incident& second) {
    if (first.severity != second.severity) {
        return first.severity < second.severity;
    }
    return first.id < second.id;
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

const Incident& IncidentDesk::add(std::string title, std::string device, Severity severity,
                                  std::string description) {
    if (lastId_ == std::numeric_limits<int>::max()) {
        throw std::overflow_error("All incident IDs have been used.");
    }

    // Allocate the list node before publishing the record in the table.
    auto node = std::make_unique<ActiveList::Node>();
    const Incident& incident = records_.insert({lastId_ + 1, std::move(title), std::move(device),
                                               severity, Status::Open, std::move(description)});
    active_.insert(std::move(node), incident);
    lastId_ = incident.id;
    return incident;
}

const Incident* IncidentDesk::find(int id) const {
    return records_.find(id);
}

std::vector<const Incident*> IncidentDesk::activeRecords() const {
    return active_.records();
}

StatusChange IncidentDesk::changeStatus(int id, Status status) {
    if (status < Status::Open || status > Status::Resolved) {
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
