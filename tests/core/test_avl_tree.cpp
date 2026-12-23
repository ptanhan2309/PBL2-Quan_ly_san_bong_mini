#include <cassert>
#include <cmath>
#include <iostream>
#include <utility>
#include <vector>

#include "Core/AVLTree.h"

void assertInOrder(const AVLTree<int, int>& tree,
                   const std::vector<int>& expected) {
    std::vector<int> actual;
    tree.forEachInOrder([&actual](const AVLTree<int, int>::Entry& entry) {
        actual.push_back(entry.key);
    });
    assert(actual == expected);
}

void testEmptyTree() {
    std::cout << "  [RUN] testEmptyTree...\n";
    AVLTree<int, int> tree;
    std::size_t visited = 0;

    assert(tree.size() == 0);
    assert(tree.height() == 0);
    assert(tree.isBalanced());
    assert(tree.find(1) == nullptr);
    assert(tree.findPrevious(1) == nullptr);
    assert(!tree.remove(1));
    tree.forEachInOrder([&visited](const AVLTree<int, int>::Entry&) {
        ++visited;
    });
    assert(visited == 0);

    tree.clear();
    tree.clear();
    assert(tree.size() == 0);
}

void testLeftLeftRotation() {
    std::cout << "  [RUN] testLeftLeftRotation...\n";
    AVLTree<int, int> tree;
    assert(tree.insert(30, 30));
    assert(tree.insert(20, 20));
    assert(tree.insert(10, 10));
    assert(tree.height() == 2);
    assert(tree.isBalanced());
    assertInOrder(tree, {10, 20, 30});
}

void testRightRightRotation() {
    std::cout << "  [RUN] testRightRightRotation...\n";
    AVLTree<int, int> tree;
    assert(tree.insert(10, 10));
    assert(tree.insert(20, 20));
    assert(tree.insert(30, 30));
    assert(tree.height() == 2);
    assert(tree.isBalanced());
    assertInOrder(tree, {10, 20, 30});
}

void testLeftRightRotation() {
    std::cout << "  [RUN] testLeftRightRotation...\n";
    AVLTree<int, int> tree;
    assert(tree.insert(30, 30));
    assert(tree.insert(10, 10));
    assert(tree.insert(20, 20));
    assert(tree.height() == 2);
    assert(tree.isBalanced());
    assertInOrder(tree, {10, 20, 30});
}

void testRightLeftRotation() {
    std::cout << "  [RUN] testRightLeftRotation...\n";
    AVLTree<int, int> tree;
    assert(tree.insert(10, 10));
    assert(tree.insert(30, 30));
    assert(tree.insert(20, 20));
    assert(tree.height() == 2);
    assert(tree.isBalanced());
    assertInOrder(tree, {10, 20, 30});
}

void testDuplicateKey() {
    std::cout << "  [RUN] testDuplicateKey...\n";
    AVLTree<int, int> tree;
    assert(tree.insert(7, 70));
    assert(!tree.insert(7, 700));
    assert(tree.size() == 1);
    assert(tree.find(7) != nullptr);
    assert(*tree.find(7) == 700);
}

void testFindPrevious() {
    std::cout << "  [RUN] testFindPrevious...\n";
    AVLTree<int, int> tree;
    for (int key : {20, 10, 30, 25, 40}) {
        assert(tree.insert(key, key * 10));
    }

    const auto* previous = tree.findPrevious(26);
    assert(previous != nullptr);
    assert(previous->key == 25);
    assert(previous->value == 250);
    assert(tree.findPrevious(10) == nullptr);
}

void testRemoveLeafNode() {
    std::cout << "  [RUN] testRemoveLeafNode...\n";
    AVLTree<int, int> tree;
    tree.insert(20, 20);
    tree.insert(10, 10);
    tree.insert(30, 30);

    assert(tree.remove(10));
    assert(!tree.remove(10));
    assert(tree.find(10) == nullptr);
    assert(tree.size() == 2);
    assert(tree.isBalanced());
    assertInOrder(tree, {20, 30});
}

void testRemoveNodeWithOneChild() {
    std::cout << "  [RUN] testRemoveNodeWithOneChild...\n";
    AVLTree<int, int> tree;
    for (int key : {20, 10, 30, 25}) {
        tree.insert(key, key);
    }

    assert(tree.remove(30));
    assert(tree.find(25) != nullptr);
    assert(*tree.find(25) == 25);
    assert(tree.size() == 3);
    assert(tree.isBalanced());
    assertInOrder(tree, {10, 20, 25});
}

void testRemoveNodeWithTwoChildren() {
    std::cout << "  [RUN] testRemoveNodeWithTwoChildren...\n";
    AVLTree<int, int> tree;
    for (int key : {20, 10, 30, 25, 40}) {
        tree.insert(key, key);
    }

    assert(tree.remove(30));
    assert(tree.find(30) == nullptr);
    assert(tree.find(25) != nullptr);
    assert(tree.find(40) != nullptr);
    assert(tree.size() == 4);
    assert(tree.isBalanced());
    assertInOrder(tree, {10, 20, 25, 40});
}

void testIncreasingKeysStayBalanced() {
    std::cout << "  [RUN] testIncreasingKeysStayBalanced...\n";
    AVLTree<int, int> tree;
    const int count = 1000;
    for (int key = 0; key < count; ++key) {
        assert(tree.insert(key, key));
    }

    const std::size_t heightLimit =
        2 * static_cast<std::size_t>(std::ceil(std::log2(count + 1)));
    assert(tree.size() == static_cast<std::size_t>(count));
    assert(tree.height() <= heightLimit);
    assert(tree.isBalanced());

    std::vector<int> expected;
    expected.reserve(static_cast<std::size_t>(count));
    for (int key = 0; key < count; ++key) {
        expected.push_back(key);
    }
    assertInOrder(tree, expected);
}

struct TrackedValue {
    static int liveCount;

    explicit TrackedValue(int initialValue) : value(initialValue) {
        ++liveCount;
    }

    TrackedValue(const TrackedValue& other) : value(other.value) {
        ++liveCount;
    }

    TrackedValue(TrackedValue&& other) noexcept : value(other.value) {
        ++liveCount;
    }

    TrackedValue& operator=(const TrackedValue& other) {
        value = other.value;
        return *this;
    }

    TrackedValue& operator=(TrackedValue&& other) noexcept {
        value = other.value;
        return *this;
    }

    ~TrackedValue() {
        --liveCount;
    }

    int value;
};

int TrackedValue::liveCount = 0;

void testCopyMoveAndLifetime() {
    std::cout << "  [RUN] testCopyMoveAndLifetime...\n";
    assert(TrackedValue::liveCount == 0);
    {
        AVLTree<int, TrackedValue> original;
        original.insert(1, TrackedValue(10));
        original.insert(2, TrackedValue(20));

        AVLTree<int, TrackedValue> copied(original);
        assert(copied.size() == 2);
        assert(copied.find(1) != nullptr);
        assert(copied.find(1)->value == 10);
        assert(copied.remove(1));
        assert(original.find(1) != nullptr);

        AVLTree<int, TrackedValue> assigned;
        assigned.insert(9, TrackedValue(90));
        assigned = original;
        assert(assigned.size() == 2);
        assigned = assigned;
        assert(assigned.size() == 2);

        AVLTree<int, TrackedValue> moved(std::move(copied));
        assert(copied.size() == 0);
        assert(moved.size() == 1);

        AVLTree<int, TrackedValue> moveAssigned;
        moveAssigned = std::move(moved);
        assert(moved.size() == 0);
        assert(moveAssigned.size() == 1);
    }
    assert(TrackedValue::liveCount == 0);
}

int main() {
    std::cout << "=== CORE UNIT TEST: AVLTree ===\n";
    testEmptyTree();
    testLeftLeftRotation();
    testRightRightRotation();
    testLeftRightRotation();
    testRightLeftRotation();
    testDuplicateKey();
    testFindPrevious();
    testRemoveLeafNode();
    testRemoveNodeWithOneChild();
    testRemoveNodeWithTwoChildren();
    testIncreasingKeysStayBalanced();
    testCopyMoveAndLifetime();
    std::cout << ">>> AVLTREE TESTS COMPLETED <<<\n\n";
    return 0;
}
