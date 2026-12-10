#include "network_map.h"

#include "algorithms.h"

#include <limits>
#include <stdexcept>
#include <utility>

VertexQueue::~VertexQueue() {
    // Release one node at a time so a long queue does not cause deep recursive destruction.
    while (front_) {
        front_ = std::move(front_->next);
    }
}

void VertexQueue::push(int vertex) {
    auto node = std::make_unique<Node>();
    node->vertex = vertex;
    Node* added = node.get();
    if (back_) {
        back_->next = std::move(node);
    } else {
        front_ = std::move(node);
    }
    back_ = added;
}

int VertexQueue::pop() {
    const int vertex = front_->vertex;
    front_ = std::move(front_->next);
    if (!front_) {
        back_ = nullptr;
    }
    return vertex;
}

bool MinHeap::before(const Item& first, const Item& second) {
    if (first.priority != second.priority) {
        return first.priority < second.priority;
    }
    return first.id < second.id;
}

void MinHeap::push(Item item) {
    // Add at the end of the array, then swap upward while the new item beats its parent.
    items_.push_back(item);
    std::size_t child = items_.size() - 1;
    while (child > 0) {
        const std::size_t parent = (child - 1) / 2;
        if (!before(items_[child], items_[parent])) {
            break;
        }
        std::swap(items_[child], items_[parent]);
        child = parent;
    }
}

MinHeap::Item MinHeap::pop() {
    // The root is the minimum. Move the last item to the root, then swap it downward with its
    // smaller child until both children are larger.
    const Item top = items_.front();
    items_.front() = items_.back();
    items_.pop_back();

    std::size_t parent = 0;
    while (true) {
        const std::size_t left = 2 * parent + 1;
        const std::size_t right = 2 * parent + 2;
        std::size_t smallest = parent;
        if (left < items_.size() && before(items_[left], items_[smallest])) {
            smallest = left;
        }
        if (right < items_.size() && before(items_[right], items_[smallest])) {
            smallest = right;
        }
        if (smallest == parent) {
            break;
        }
        std::swap(items_[parent], items_[smallest]);
        parent = smallest;
    }
    return top;
}

NetworkMap::NetworkMap(const std::vector<NetworkLink>& links) {
    for (std::size_t index = 0; index < links.size(); ++index) {
        const NetworkLink& link = links[index];
        const std::string where = "Invalid network link " + std::to_string(index + 1) + ": ";
        if (!hasRequiredText(link.from) || !hasRequiredText(link.to)) {
            throw std::invalid_argument(where + "device names are required.");
        }
        if (link.from == link.to) {
            throw std::invalid_argument(where + "a device cannot link to itself.");
        }
        if (link.cost < 1 || link.cost > maxCost) {
            throw std::invalid_argument(where + "cost must be from 1 to 1000.");
        }
    }

    // Collect every device name, sort with merge sort, and drop duplicates.
    std::vector<std::string> all;
    for (const NetworkLink& link : links) {
        all.push_back(link.from);
        all.push_back(link.to);
    }
    mergeSort(all, [](const std::string& first, const std::string& second) { return first < second; });
    for (std::string& name : all) {
        if (names_.empty() || names_.back() != name) {
            names_.push_back(std::move(name));
        }
    }

    // Each undirected link becomes two directed edges, one in each device's list.
    adjacency_.resize(names_.size());
    for (const NetworkLink& link : links) {
        const int from = indexOf(link.from);
        const int to = indexOf(link.to);
        adjacency_[from].push_back({to, link.cost});
        adjacency_[to].push_back({from, link.cost});
    }
    linkCount_ = links.size();
}

int NetworkMap::indexOf(const std::string& device) const {
    return binarySearch(names_, device);
}

std::vector<DeviceReach> NetworkMap::withinHops(const std::string& start, int maxHops) const {
    std::vector<DeviceReach> reached;
    const int source = indexOf(start);
    if (source < 0 || maxHops < 0) {
        return reached;
    }

    // hops[v] == -1 means v has not been discovered yet.
    std::vector<int> hops(names_.size(), -1);
    VertexQueue queue;
    hops[source] = 0;
    queue.push(source);
    while (!queue.empty()) {
        const int vertex = queue.pop();
        reached.push_back({names_[vertex], hops[vertex]});
        if (hops[vertex] == maxHops) {
            continue;  // Do not look past the hop limit.
        }
        for (const Edge& edge : adjacency_[vertex]) {
            if (hops[edge.to] < 0) {
                hops[edge.to] = hops[vertex] + 1;
                queue.push(edge.to);
            }
        }
    }
    return reached;
}

std::optional<NetworkPath> NetworkMap::cheapestPath(const std::string& from, const std::string& to) const {
    const int source = indexOf(from);
    const int target = indexOf(to);
    if (source < 0 || target < 0) {
        return std::nullopt;
    }

    // Costs are at most 1000, so int totals are safe for any realistic map size.
    constexpr int unreached = std::numeric_limits<int>::max();
    std::vector<int> distance(names_.size(), unreached);
    std::vector<int> previous(names_.size(), -1);
    MinHeap heap;
    distance[source] = 0;
    heap.push({0, source});

    while (!heap.empty()) {
        const MinHeap::Item item = heap.pop();
        const int vertex = item.id;
        // A vertex can be in the heap more than once. Skip entries for paths we already beat.
        if (item.priority > distance[vertex]) {
            continue;
        }
        if (vertex == target) {
            break;  // Greedy choice: the smallest popped distance is final, since costs are positive.
        }
        for (const Edge& edge : adjacency_[vertex]) {
            const int candidate = item.priority + edge.cost;
            if (candidate < distance[edge.to]) {
                distance[edge.to] = candidate;
                previous[edge.to] = vertex;
                heap.push({candidate, edge.to});
            }
        }
    }

    if (distance[target] == unreached) {
        return std::nullopt;
    }
    // Walk the previous links back from the target, then reverse to get start -> target order.
    std::vector<std::string> backward;
    for (int vertex = target; vertex != -1; vertex = previous[vertex]) {
        backward.push_back(names_[vertex]);
    }
    NetworkPath path{distance[target], {}};
    for (auto name = backward.rbegin(); name != backward.rend(); ++name) {
        path.devices.push_back(*name);
    }
    return path;
}

std::vector<ExposedDevice> blastRadius(const IncidentDesk& desk, const NetworkMap& network,
                                       const std::string& device, int maxHops) {
    std::vector<ExposedDevice> exposed;
    for (const DeviceReach& reach : network.withinHops(device, maxHops)) {
        ExposedDevice entry{reach.device, reach.hops, {}};
        for (const Incident* incident : desk.incidentsOnDevice(reach.device)) {
            if (incident->status != Status::Resolved) {
                entry.activeIncidents.push_back(incident);
            }
        }
        exposed.push_back(std::move(entry));
    }
    return exposed;
}
