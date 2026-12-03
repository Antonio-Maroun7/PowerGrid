/*
 * Project: Power Grid & Generator Network in C++
 * Course: CSIS217 - Advanced Data Structures
 * Authors: Antonio Maroun, George Frangieh
 * Date: December 2026
 * File: MinHeap.h
 * Description: A binary min-heap written by us, stored in a vector.
 * For the element at index i:  parent = (i-1)/2,  left = 2i+1,  right = 2i+2.
 * Heap property: no child compares smaller than its parent,
 * so the smallest element is always at index 0.
 * T must provide operator< . In this project T = Request.
 *
 * Cost (n = number of elements, with constant-time comparisons and copies):
 *   insert     : O(log n) amortized, including growth of the vector
 *   extractMin : O(log n)  (move last to root, sift down)
 *   isEmpty, size, peek : O(1)
 *   storage    : O(peak size), since capacity is retained after removal
 *   sift work  : O(1) extra space
 */
#ifndef MINHEAP_H
#define MINHEAP_H

#include <vector>

template <typename T>
class MinHeap {
private:
    std::vector<T> data;   // the heap array

    // Purpose: swap two cells of the array (we may not use <algorithm>).
    // Input: i, j = indexes.
    // Output: None.
    void swapCells(int i, int j) {
        T tmp = data[i];
        data[i] = data[j];
        data[j] = tmp;
    }

    // Purpose: move the element at index i up until its parent is not bigger.
    // Input: i = index of the element just inserted.
    // Output: None.
    void siftUp(int i) {
        while (i > 0) {
            int parent = (i - 1) / 2;
            if (data[i] < data[parent]) {
                swapCells(i, parent);
                i = parent;
            } else {
                break;
            }
        }
    }

    // Purpose: move the element at index i down until both children are not smaller.
    // Input: i = index (0 after an extractMin).
    // Output: None.
    void siftDown(int i) {
        int n = (int)data.size();
        while (true) {
            int left = 2 * i + 1;
            int right = 2 * i + 2;
            int smallest = i;
            if (left < n && data[left] < data[smallest]) smallest = left;
            if (right < n && data[right] < data[smallest]) smallest = right;
            if (smallest == i) break;
            swapCells(i, smallest);
            i = smallest;
        }
    }

public:
    // Purpose: add an element to the heap.
    // Input: item = element to add.
    // Output: None.
    void insert(const T& item) {
        data.push_back(item);
        siftUp((int)data.size() - 1);
    }

    // Purpose: remove and return the smallest element.
    // Input: None (the heap must not be empty - check isEmpty() first).
    // Output: the smallest element.
    T extractMin() {
        T top = data[0];
        data[0] = data[data.size() - 1];
        data.pop_back();
        if (!data.empty()) siftDown(0);
        return top;
    }

    // Purpose: look at the smallest element without removing it.
    // Input: None.
    // Output: the smallest element (heap must not be empty).
    const T& peek() const { return data[0]; }

    // Purpose: check whether the heap has any elements.
    // Input: None.
    // Output: true if it holds no elements.
    bool isEmpty() const { return data.empty(); }

    // Purpose: get the number of elements.
    // Input: None.
    // Output: the size.
    int size() const { return (int)data.size(); }

    // Purpose: remove all elements.
    // Input: None.
    // Output: None.
    void clear() { data.clear(); }
};

#endif
