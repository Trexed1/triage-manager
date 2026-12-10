#ifndef NETWORK_MAP_H
#define NETWORK_MAP_H

#include "incident_desk.h"

#include <cstddef>
#include <memory>
#include <optional>
#include <string>
#include <vector>

// Chapter 5: a FIFO queue of vertex numbers, built as a singly linked list with front and back
// pointers. Breadth-first search uses it. push and pop are O(1).
class VertexQueue {
public:
    ~VertexQueue();
    void push(int vertex);
    int pop();  // Precondition: the queue is not empty.
    bool empty() const { return !front_; }

private:
    struct Node {
        int vertex;
        std::unique_ptr<Node> next;
    };
    std::unique_ptr<Node> front_;  // Owns the chain from front to back.
    Node* back_ = nullptr;         // Borrowed pointer to the last node, for O(1) push.
};

// Chapter 9: a binary min-heap stored in a vector (a complete binary tree in array form).
// It is the priority queue for Dijkstra's algorithm (priority = distance, id = vertex) and for
// Huffman coding (priority = character count, id = tree node). Items compare by priority, then by
// id, so ties always come out in the same order.
// Parent(i) = (i - 1) / 2, left child = 2i + 1, right child = 2i + 2.
class MinHeap {
public:
    struct Item {
        int priority;
        int id;
    };

    void push(Item item);  // Sift up. O(log n), amortized for vector growth.
    Item pop();            // Remove the root, then sift down. O(log n). Precondition: not empty.
    bool empty() const { return items_.empty(); }
    std::size_t size() const { return items_.size(); }

private:
    std::vector<Item> items_;
    static bool before(const Item& first, const Item& second);
};

// One undirected, weighted connection between two devices. Cost is a fictional "effort to cross"
// value from 1 to 1000. A lower cost means an attacker could cross that link more easily.
struct NetworkLink {
    std::string from;
    std::string to;
    int cost;
};

struct DeviceReach {
    std::string device;
    int hops;
};

struct NetworkPath {
    int cost;
    std::vector<std::string> devices;
};

// Chapter 10: an undirected weighted graph stored as an adjacency list.
// Device names are sorted once and stored in a vector, and a device's position in that vector is
// its vertex number. Binary search (Chapter 2) turns a name into a vertex number in O(log V).
class NetworkMap {
public:
    static constexpr int maxCost = 1000;

    NetworkMap() = default;
    // Throws std::invalid_argument for a blank name, a link from a device to itself, or a bad cost.
    explicit NetworkMap(const std::vector<NetworkLink>& links);

    bool empty() const { return names_.empty(); }
    std::size_t deviceCount() const { return names_.size(); }
    std::size_t linkCount() const { return linkCount_; }
    bool contains(const std::string& device) const { return indexOf(device) >= 0; }
    const std::vector<std::string>& devices() const { return names_; }  // Sorted A-Z.

    // Breadth-first search: every device within maxHops links of start, in BFS order, with its
    // hop count. Empty if start is not on the map. O(V + E).
    std::vector<DeviceReach> withinHops(const std::string& start, int maxHops) const;
    // Dijkstra's algorithm with the min-heap: the path with the lowest total cost.
    // Empty if either device is missing or no path exists. O((V + E) log V).
    std::optional<NetworkPath> cheapestPath(const std::string& from, const std::string& to) const;

private:
    struct Edge {
        int to;
        int cost;
    };

    std::vector<std::string> names_;               // Sorted; index = vertex number.
    std::vector<std::vector<Edge>> adjacency_;     // adjacency_[v] lists the edges leaving v.
    std::size_t linkCount_ = 0;

    int indexOf(const std::string& device) const;
};

// Combines the graph with the desk: devices within maxHops of `device`, each paired with the
// active (Open or In Progress) incidents the device index reports for it.
struct ExposedDevice {
    std::string device;
    int hops;
    std::vector<const Incident*> activeIncidents;
};

std::vector<ExposedDevice> blastRadius(const IncidentDesk& desk, const NetworkMap& network,
                                       const std::string& device, int maxHops);

#endif
