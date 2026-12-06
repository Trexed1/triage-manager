#ifndef INCIDENT_DESK_H
#define INCIDENT_DESK_H

#include <array>
#include <memory>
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

class IncidentTable {
public:
    ~IncidentTable();
    Incident& insert(Incident incident);
    Incident* find(int id);
    const Incident* find(int id) const;

private:
    struct Node {
        Incident incident;
        std::unique_ptr<Node> next;
    };

    static constexpr int bucketCount = 17;
    std::array<std::unique_ptr<Node>, bucketCount> buckets_{};
    Node* findNode(int id) const;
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

class IncidentDesk {
public:
    const Incident& add(std::string title, std::string device, Severity severity,
                        std::string description);
    const Incident* find(int id) const;
    std::vector<const Incident*> activeRecords() const;
    StatusChange changeStatus(int id, Status status);
    const Incident* undo();

private:
    // Members are destroyed in reverse order, so the list dies before its records.
    IncidentTable records_;
    ActiveList active_;
    UndoStack history_;
    int lastId_ = 0;

    void applyStatus(Incident& incident, Status status);
};

#endif
