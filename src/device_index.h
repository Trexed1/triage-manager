#ifndef DEVICE_INDEX_H
#define DEVICE_INDEX_H

#include <cstddef>
#include <memory>
#include <string>
#include <vector>

// Chapters 7 and 8: an AVL tree, which is a binary search tree that rebalances itself.
// The key is the affected device name. Each node keeps the IDs of every incident on that device,
// in increasing order. The hash table still owns the incident records; this tree stores only IDs.
//
// Incidents are never deleted, so the tree only needs insertion, search, and traversal.
class DeviceIndex {
public:
    struct Entry {
        std::string device;
        std::vector<int> ids;
    };

    // Adds an incident ID under its device, creating the device node if needed. O(log d) for d devices.
    void add(const std::string& device, int id);
    // Returns the IDs recorded for a device, or nullptr if the device is absent. O(log d).
    const std::vector<int>* find(const std::string& device) const;
    // Inorder traversal, which visits devices in sorted (A-Z) order. O(d + total IDs).
    std::vector<Entry> inOrder() const;

    std::size_t deviceCount() const { return size_; }
    int height() const;
    // Checks the BST ordering, stored heights, and AVL balance factor at every node. O(d).
    bool valid() const;

private:
    struct Node {
        std::string device;
        std::vector<int> ids;
        int height = 1;  // A leaf has height 1, and an empty subtree has height 0.
        std::unique_ptr<Node> left;
        std::unique_ptr<Node> right;
    };

    std::unique_ptr<Node> root_;
    std::size_t size_ = 0;

    std::unique_ptr<Node> insert(std::unique_ptr<Node> node, const std::string& device, int id);

    static int heightOf(const Node* node);
    static void updateHeight(Node& node);
    static int balanceOf(const Node& node);
    static std::unique_ptr<Node> rotateRight(std::unique_ptr<Node> y);
    static std::unique_ptr<Node> rotateLeft(std::unique_ptr<Node> x);
    static std::unique_ptr<Node> rebalance(std::unique_ptr<Node> node);
    static void collectInOrder(const Node* node, std::vector<Entry>& entries);
    static int checkSubtree(const Node* node, const std::string* low, const std::string* high);
};

#endif
