#include "device_index.h"

#include <algorithm>
#include <utility>

int DeviceIndex::heightOf(const Node* node) {
    return node ? node->height : 0;
}

void DeviceIndex::updateHeight(Node& node) {
    node.height = 1 + std::max(heightOf(node.left.get()), heightOf(node.right.get()));
}

// Balance factor = height of left subtree - height of right subtree.
int DeviceIndex::balanceOf(const Node& node) {
    return heightOf(node.left.get()) - heightOf(node.right.get());
}

/* Right rotation (fixes a left-heavy node):
         y              x
        / \            / \
       x   C   -->    A   y
      / \                / \
     A   B              B   C
*/
std::unique_ptr<DeviceIndex::Node> DeviceIndex::rotateRight(std::unique_ptr<Node> y) {
    std::unique_ptr<Node> x = std::move(y->left);
    y->left = std::move(x->right);
    updateHeight(*y);
    x->right = std::move(y);
    updateHeight(*x);
    return x;
}

/* Left rotation (fixes a right-heavy node):
       x                  y
      / \                / \
     A   y     -->      x   C
        / \            / \
       B   C          A   B
*/
std::unique_ptr<DeviceIndex::Node> DeviceIndex::rotateLeft(std::unique_ptr<Node> x) {
    std::unique_ptr<Node> y = std::move(x->right);
    x->right = std::move(y->left);
    updateHeight(*x);
    y->left = std::move(x);
    updateHeight(*y);
    return y;
}

// Restores the AVL rule (balance factor -1, 0, or 1) at one node after an insertion below it.
std::unique_ptr<DeviceIndex::Node> DeviceIndex::rebalance(std::unique_ptr<Node> node) {
    updateHeight(*node);
    const int balance = balanceOf(*node);
    if (balance > 1) {
        if (balanceOf(*node->left) < 0) {
            node->left = rotateLeft(std::move(node->left));  // LR case: first turn it into LL.
        }
        return rotateRight(std::move(node));                 // LL case.
    }
    if (balance < -1) {
        if (balanceOf(*node->right) > 0) {
            node->right = rotateRight(std::move(node->right));  // RL case: first turn it into RR.
        }
        return rotateLeft(std::move(node));                     // RR case.
    }
    return node;
}

std::unique_ptr<DeviceIndex::Node> DeviceIndex::insert(std::unique_ptr<Node> node,
                                                       const std::string& device, int id) {
    // Ordinary recursive BST insertion first.
    if (!node) {
        auto created = std::make_unique<Node>();
        created->device = device;
        created->ids.push_back(id);
        ++size_;
        return created;
    }
    if (device < node->device) {
        node->left = insert(std::move(node->left), device, id);
    } else if (node->device < device) {
        node->right = insert(std::move(node->right), device, id);
    } else {
        node->ids.push_back(id);  // Existing device: the tree shape does not change.
        return node;
    }
    // Then fix heights and rotate on the way back up the recursion.
    return rebalance(std::move(node));
}

void DeviceIndex::add(const std::string& device, int id) {
    root_ = insert(std::move(root_), device, id);
}

const std::vector<int>* DeviceIndex::find(const std::string& device) const {
    const Node* node = root_.get();
    while (node) {
        if (device < node->device) {
            node = node->left.get();
        } else if (node->device < device) {
            node = node->right.get();
        } else {
            return &node->ids;
        }
    }
    return nullptr;
}

// Inorder: left subtree, this node, right subtree. For a BST this visits keys in sorted order.
void DeviceIndex::collectInOrder(const Node* node, std::vector<Entry>& entries) {
    if (!node) {
        return;
    }
    collectInOrder(node->left.get(), entries);
    entries.push_back({node->device, node->ids});
    collectInOrder(node->right.get(), entries);
}

std::vector<DeviceIndex::Entry> DeviceIndex::inOrder() const {
    std::vector<Entry> entries;
    collectInOrder(root_.get(), entries);
    return entries;
}

int DeviceIndex::height() const {
    return heightOf(root_.get());
}

// Returns the subtree height, or -1 if a rule is broken. Every key must lie strictly between
// `low` and `high` (nullptr means no bound), which is what makes the tree a valid BST.
int DeviceIndex::checkSubtree(const Node* node, const std::string* low, const std::string* high) {
    if (!node) {
        return 0;
    }
    if ((low && !(*low < node->device)) || (high && !(node->device < *high))) {
        return -1;
    }
    const int left = checkSubtree(node->left.get(), low, &node->device);
    const int right = checkSubtree(node->right.get(), &node->device, high);
    if (left < 0 || right < 0 || left - right > 1 || right - left > 1 ||
        node->height != 1 + std::max(left, right)) {
        return -1;
    }
    return node->height;
}

bool DeviceIndex::valid() const {
    return checkSubtree(root_.get(), nullptr, nullptr) >= 0;
}
