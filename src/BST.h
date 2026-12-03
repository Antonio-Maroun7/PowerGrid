/*
 * Project: Power Grid & Generator Network in C++
 * Course: CSIS217 - Advanced Data Structures
 * Authors: Antonio Maroun, George Frangieh
 * Date: December 2026
 * File: BST.h
 * Description: A binary search tree keyed by a string ID (e.g. "T07"), written by us.
 * It is our "ID lookup" structure: finding an element by its ID follows one
 * path from the root instead of scanning every element.
 * The Network owns the indexed objects and can request value deletion at clear.
 *
 * Cost (n = number of keys, h = height of the tree):
 *   insert / find : O(h), O(log n) when balanced, O(n) in the worst case
 *   inorder       : O(n) time, O(h) stack and O(n) output pointers
 *   clear         : O(n) tree work and O(h) stack
 *   storage       : O(n) nodes and their keys
 */
#ifndef BST_H
#define BST_H

#include <string>
#include <vector>

template <typename T>
class BST {
private:
    // One node of the tree: the key, a pointer to the stored element, two children.
    struct Node {
        std::string key;
        T* value;
        Node* left;
        Node* right;

        // Purpose: create an index node with no children.
        // Input: k, the key, and v, the pointer stored at that key.
        // Output: None.
        Node(const std::string& k, T* v) : key(k), value(v), left(nullptr), right(nullptr) {}
    };

    Node* root;   // root of the tree (nullptr when empty)
    int count;    // number of keys stored

    // Purpose: delete index nodes in post-order and optionally delete their values.
    // Input: node, the subtree root, and deleteValues, whether to delete the objects.
    // Output: None.
    void destroy(Node* node, bool deleteValues) {
        if (node == nullptr) return;
        destroy(node->left, deleteValues);
        destroy(node->right, deleteValues);
        if (deleteValues) delete node->value;
        delete node;
    }

    // Purpose: in-order traversal (left, node, right) -> ascending key order.
    // Input: node = root of the subtree, out = vector to append to.
    // Output: the values of the subtree are appended to out.
    void inorder(Node* node, std::vector<T*>& out) const {
        if (node == nullptr) return;
        inorder(node->left, out);
        out.push_back(node->value);
        inorder(node->right, out);
    }

public:
    // Purpose: build an empty tree.
    // Input: None.
    // Output: None.
    BST() : root(nullptr), count(0) {}

    // Purpose: free all nodes (the elements themselves are not deleted).
    // Input: None.
    // Output: None.
    ~BST() { clear(); }

    // Purpose: remove every key so the tree can be reused (e.g. on reload).
    // Input: deleteValues = true only if the caller owns each distinct object
    //           and each object was indexed once. Defaults to false.
    // Output: None.
    void clear(bool deleteValues = false) {
        destroy(root, deleteValues);
        root = nullptr;
        count = 0;
    }

    // Purpose: insert a (key, value) pair. Iterative: walk down to an empty spot.
    // Input: key = ID, value = pointer to the element.
    // Output: true if inserted, false if the key already exists.
    bool insert(const std::string& key, T* value) {
        Node** link = &root;                       // the pointer we may replace
        while (*link != nullptr) {
            if (key == (*link)->key) return false; // duplicate ID
            link = (key < (*link)->key) ? &((*link)->left) : &((*link)->right);
        }
        *link = new Node(key, value);
        count++;
        return true;
    }

    // Purpose: find the element with the given key.
    // Input: key = ID to look for.
    // Output: pointer to the element, or nullptr if not found.
    T* find(const std::string& key) const {
        Node* cur = root;
        while (cur != nullptr) {
            if (key == cur->key) return cur->value;
            cur = (key < cur->key) ? cur->left : cur->right;
        }
        return nullptr;
    }

    // Purpose: list all elements in ascending ID order.
    // Input: out = vector to fill (it is cleared first).
    // Output: out holds every element, sorted by ID.
    void toSortedVector(std::vector<T*>& out) const {
        out.clear();
        inorder(root, out);
    }

    // Purpose: get the number of keys stored in O(1).
    // Input: None.
    // Output: the count.
    int size() const { return count; }

    // Purpose: prevent constructing a second owner of the index nodes.
    // Input: source BST.
    // Output: None (deleted).
    BST(const BST&) = delete;

    // Purpose: prevent sharing the index nodes through assignment.
    // Input: source BST.
    // Output: None (deleted).
    BST& operator=(const BST&) = delete;
};

#endif
