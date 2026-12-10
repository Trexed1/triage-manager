#ifndef INCIDENT_DESK_H
#define INCIDENT_DESK_H

#include "device_index.h"

#include <array>
#include <cstddef>
#include <memory>
#include <optional>
#include <string>
#include <vector>

enum class Severity { Critical = 1, High, Medium, Low };
enum class Status { Open = 1, InProgress, Resolved };

struct Incident {
    int id;
    std::string title;
    std::string device;
    Severity severity;
    Status status;
    std::string description;
};

bool hasRequiredText(const std::string& text);
// Display names shared by the terminal menu and the dashboard.
const char* severityName(Severity severity);
const char* statusName(Status status);

// Separate-chaining hash table keyed by incident ID. It owns every record for the whole session.
class IncidentTable {
public:
    static constexpr std::size_t initialBuckets = 17;

    IncidentTable();
    ~IncidentTable();
    Incident& insert(Incident incident);
    Incident* find(int id);
    const Incident* find(int id) const;
    std::vector<const Incident*> records() const;

    std::size_t size() const { return size_; }
    std::size_t bucketCount() const { return buckets_.size(); }
    // Load factor = number of records / number of buckets. Insert keeps it at or below 0.75.
    double loadFactor() const { return static_cast<double>(size_) / static_cast<double>(buckets_.size()); }

private:
    struct Node {
        Incident incident;
        std::unique_ptr<Node> next;
    };

    std::vector<std::unique_ptr<Node>> buckets_;
    std::size_t size_ = 0;
    Node* findNode(int id) const;
    void rehash(std::size_t newBucketCount);
};

class ActiveList {
public:
    struct Node {
        const Incident* incident = nullptr;
        std::unique_ptr<Node> next;
    };

    ~ActiveList();
    void insert(std::unique_ptr<Node> node, const Incident& incident);
    void remove(int id);
    std::vector<const Incident*> records() const;

private:
    std::unique_ptr<Node> head_;
};

class UndoStack {
public:
    struct Entry {
        int id;
        Status previousStatus;
        std::unique_ptr<Entry> next;
    };

    ~UndoStack();
    void push(std::unique_ptr<Entry> entry);
    const Entry* top() const;
    void pop();

private:
    std::unique_ptr<Entry> top_;
};

enum class StatusChange { Changed, NotFound, Unchanged, Invalid };

struct IncidentSummary {
    std::size_t open = 0;
    std::size_t inProgress = 0;
    std::size_t resolved = 0;
    std::array<std::size_t, 4> bySeverity{};
    std::size_t hashBuckets = 0;
    double loadFactor = 0.0;

    std::size_t active() const { return open + inProgress; }
    std::size_t total() const { return active() + resolved; }
};

class IncidentDesk {
public:
    IncidentDesk() = default;
    explicit IncidentDesk(std::vector<Incident> incidents);

    const Incident& add(std::string title, std::string device, Severity severity,
                        std::string description);
    const Incident* find(int id) const;
    std::vector<const Incident*> activeRecords() const;
    std::vector<const Incident*> filterRecords(std::optional<Severity> severity = std::nullopt,
                                               std::optional<Status> status = std::nullopt) const;
    IncidentSummary summary() const;
    StatusChange changeStatus(int id, Status status);
    const Incident* undo();

    // Device index (AVL tree) operations.
    std::vector<DeviceIndex::Entry> devicesInOrder() const;
    std::vector<const Incident*> incidentsOnDevice(const std::string& device) const;
    int deviceTreeHeight() const { return devices_.height(); }

private:
    // Members are destroyed in reverse order, so the list dies before its records.
    IncidentTable records_;
    ActiveList active_;
    UndoStack history_;
    DeviceIndex devices_;  // Stores IDs only, so its lifetime does not depend on the table.
    int lastId_ = 0;

    const Incident& storeRecord(Incident incident);
    void applyStatus(Incident& incident, Status status);
};

#endif
