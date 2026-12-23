#pragma once

#include <cstddef>
#include <utility>

// LÝ DO CHỌN: Cây AVL tự cài đặt giữ các khóa có thứ tự và cân bằng chiều cao.
// insert, remove, find, findPrevious: O(log n); duyệt và clear: O(n);
// size, height: O(1); kiểm tra toàn cây cân bằng: O(n).
template <typename Key, typename Value>
class AVLTree {
public:
    struct Entry {
        Key key;
        Value value;
    };

    // LÝ DO CHỌN: Khởi tạo cây rỗng không cấp phát node, O(1).
    AVLTree() noexcept : root_(nullptr), size_(0) {}

    // LÝ DO CHỌN: Hủy toàn bộ node do cây sở hữu, O(n).
    ~AVLTree() noexcept {
        clear();
    }

    // LÝ DO CHỌN: Sao chép sâu để hai cây sở hữu bộ nhớ độc lập, O(n).
    AVLTree(const AVLTree& other)
        : root_(cloneNode(other.root_)), size_(other.size_) {}
    AVLTree& operator=(const AVLTree& other) {
        if (this != &other) {
            AVLTree copy(other);
            swap(copy);
        }
        return *this;
    }

    // LÝ DO CHỌN: Chuyển quyền sở hữu gốc cây, O(1); cây nguồn trở thành rỗng.
    AVLTree(AVLTree&& other) noexcept
        : root_(other.root_), size_(other.size_) {
        other.root_ = nullptr;
        other.size_ = 0;
    }
    AVLTree& operator=(AVLTree&& other) noexcept {
        if (this != &other) {
            clear();
            root_ = other.root_;
            size_ = other.size_;
            other.root_ = nullptr;
            other.size_ = 0;
        }
        return *this;
    }

    // LÝ DO CHỌN: Hoán đổi gốc và số phần tử mà không sao chép node, O(1).
    void swap(AVLTree& other) noexcept {
        std::swap(root_, other.root_);
        std::swap(size_, other.size_);
    }

    // LÝ DO CHỌN: Khóa trùng cập nhật Value, không tăng size; tìm/chèn O(log n).
    bool insert(const Key& key, Value value) {
        bool inserted = false;
        root_ = insertNode(root_, key, value, inserted);
        if (inserted) ++size_;
        return inserted;
    }

    // LÝ DO CHỌN: Xóa khóa nếu tồn tại; cân bằng lại đường đi từ node bị xóa, O(log n).
    bool remove(const Key& key) {
        bool removed = false;
        root_ = removeNode(root_, key, removed);
        if (removed) --size_;
        return removed;
    }

    // LÝ DO CHỌN: Trả con trỏ Value hoặc nullptr; con trỏ mất hiệu lực khi xóa node,
    // clear, gán lại hoặc hủy cây. Tìm kiếm O(log n).
    Value* find(const Key& key) {
        Node* node = root_;
        while (node != nullptr) {
            if (key < node->entry.key) {
                node = node->left;
            } else if (node->entry.key < key) {
                node = node->right;
            } else {
                return &node->entry.value;
            }
        }
        return nullptr;
    }
    const Value* find(const Key& key) const {
        const Node* node = root_;
        while (node != nullptr) {
            if (key < node->entry.key) {
                node = node->left;
            } else if (node->entry.key < key) {
                node = node->right;
            } else {
                return &node->entry.value;
            }
        }
        return nullptr;
    }

    // LÝ DO CHỌN: Trả Entry có khóa lớn nhất nhỏ hơn key, hoặc nullptr; O(log n).
    const Entry* findPrevious(const Key& key) const {
        const Node* node = root_;
        const Node* previous = nullptr;
        while (node != nullptr) {
            if (node->entry.key < key) {
                previous = node;
                node = node->right;
            } else {
                node = node->left;
            }
        }
        return previous == nullptr ? nullptr : &previous->entry;
    }

    // LÝ DO CHỌN: Duyệt inorder cho kết quả theo thứ tự khóa, O(n) thời gian và O(h) ngăn xếp.
    template <typename Function>
    void forEachInOrder(Function&& visit) const {
        visitInOrder(root_, visit);
    }

    // LÝ DO CHỌN: Bộ đếm được cập nhật khi chèn/xóa nên truy vấn kích thước O(1).
    std::size_t size() const noexcept {
        return size_;
    }

    // LÝ DO CHỌN: Chiều cao được lưu ở từng node; cây rỗng có chiều cao 0, lá là 1, O(1).
    std::size_t height() const noexcept {
        return nodeHeight(root_);
    }

    // LÝ DO CHỌN: Kiểm tra chênh lệch chiều cao tại mọi node, phục vụ xác nhận bất biến AVL, O(n).
    bool isBalanced() const noexcept {
        std::size_t actualHeight = 0;
        return checkBalance(root_, actualHeight);
    }

    // LÝ DO CHỌN: Giải phóng toàn bộ node và đưa cây về rỗng, O(n).
    void clear() noexcept {
        destroyNode(root_);
        root_ = nullptr;
        size_ = 0;
    }

private:
    struct Node {
        Entry entry;
        Node* left;
        Node* right;
        std::size_t height;

        Node(const Key& nodeKey, Value&& nodeValue)
            : entry{nodeKey, std::move(nodeValue)}, left(nullptr),
              right(nullptr), height(1) {}
        Node(const Key& nodeKey, const Value& nodeValue)
            : entry{nodeKey, nodeValue}, left(nullptr), right(nullptr),
              height(1) {}
    };

    Node* root_;
    std::size_t size_;

    // LÝ DO CHỌN: Tái cân bằng trên đường đi giữ insert/remove O(log n);
    // sao chép, giải phóng và kiểm tra cân bằng duyệt toàn cây O(n).
    static std::size_t nodeHeight(const Node* node) noexcept {
        return node == nullptr ? 0 : node->height;
    }

    static void updateHeight(Node* node) noexcept {
        const std::size_t leftHeight = nodeHeight(node->left);
        const std::size_t rightHeight = nodeHeight(node->right);
        node->height = (leftHeight > rightHeight ? leftHeight : rightHeight) + 1;
    }

    // LÝ DO CHỌN: Mỗi phép quay cập nhật hai chiều cao cục bộ, O(1).
    static Node* rotateRight(Node* root) noexcept {
        Node* newRoot = root->left;
        root->left = newRoot->right;
        newRoot->right = root;
        updateHeight(root);
        updateHeight(newRoot);
        return newRoot;
    }

    static Node* rotateLeft(Node* root) noexcept {
        Node* newRoot = root->right;
        root->right = newRoot->left;
        newRoot->left = root;
        updateHeight(root);
        updateHeight(newRoot);
        return newRoot;
    }

    static Node* rebalance(Node* node) noexcept {
        if (node == nullptr) return nullptr;
        updateHeight(node);

        const std::size_t leftHeight = nodeHeight(node->left);
        const std::size_t rightHeight = nodeHeight(node->right);
        if (leftHeight > rightHeight && leftHeight - rightHeight > 1) {
            if (nodeHeight(node->left->right) >
                nodeHeight(node->left->left)) {
                node->left = rotateLeft(node->left);
            }
            return rotateRight(node);
        }
        if (rightHeight > leftHeight && rightHeight - leftHeight > 1) {
            if (nodeHeight(node->right->left) >
                nodeHeight(node->right->right)) {
                node->right = rotateRight(node->right);
            }
            return rotateLeft(node);
        }
        return node;
    }

    static Node* insertNode(Node* node, const Key& key, Value& value,
                            bool& inserted) {
        if (node == nullptr) {
            inserted = true;
            return new Node(key, std::move(value));
        }
        if (key < node->entry.key) {
            node->left = insertNode(node->left, key, value, inserted);
        } else if (node->entry.key < key) {
            node->right = insertNode(node->right, key, value, inserted);
        } else {
            node->entry.value = std::move(value);
            return node;
        }
        return rebalance(node);
    }

    static Node* detachMinimum(Node* node, Node*& minimum) noexcept {
        if (node->left == nullptr) {
            minimum = node;
            return node->right;
        }
        node->left = detachMinimum(node->left, minimum);
        return rebalance(node);
    }

    static Node* removeNode(Node* node, const Key& key, bool& removed) {
        if (node == nullptr) return nullptr;
        if (key < node->entry.key) {
            node->left = removeNode(node->left, key, removed);
        } else if (node->entry.key < key) {
            node->right = removeNode(node->right, key, removed);
        } else {
            removed = true;
            if (node->left == nullptr || node->right == nullptr) {
                Node* child = node->left != nullptr ? node->left : node->right;
                delete node;
                return child;
            }

            Node* replacement = nullptr;
            Node* newRight = detachMinimum(node->right, replacement);
            replacement->left = node->left;
            replacement->right = newRight;
            node->left = nullptr;
            node->right = nullptr;
            delete node;
            return rebalance(replacement);
        }
        return rebalance(node);
    }

    static Node* cloneNode(const Node* node) {
        if (node == nullptr) return nullptr;
        Node* copy = new Node(node->entry.key, node->entry.value);
        try {
            copy->left = cloneNode(node->left);
            copy->right = cloneNode(node->right);
            copy->height = node->height;
        } catch (...) {
            destroyNode(copy);
            throw;
        }
        return copy;
    }

    static void destroyNode(Node* node) noexcept {
        if (node == nullptr) return;
        destroyNode(node->left);
        destroyNode(node->right);
        delete node;
    }

    static bool checkBalance(const Node* node,
                             std::size_t& actualHeight) noexcept {
        if (node == nullptr) {
            actualHeight = 0;
            return true;
        }
        std::size_t leftHeight = 0;
        std::size_t rightHeight = 0;
        if (!checkBalance(node->left, leftHeight) ||
            !checkBalance(node->right, rightHeight)) {
            return false;
        }
        if ((leftHeight > rightHeight && leftHeight - rightHeight > 1) ||
            (rightHeight > leftHeight && rightHeight - leftHeight > 1)) {
            return false;
        }
        actualHeight = (leftHeight > rightHeight ? leftHeight : rightHeight) + 1;
        return node->height == actualHeight;
    }

    template <typename Function>
    static void visitInOrder(const Node* node, Function& visit) {
        if (node == nullptr) return;
        visitInOrder(node->left, visit);
        visit(node->entry);
        visitInOrder(node->right, visit);
    }
};
