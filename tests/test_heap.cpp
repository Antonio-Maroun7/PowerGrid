/*
 * Project: Power Grid & Generator Network in C++
 * Course: CSIS217 - Advanced Data Structures
 * Authors: Antonio Maroun, George Frangieh
 * Date: December 2026
 * File: test_heap.cpp
 * Description: Checks min-heap ordering, duplicate elements, peeking, and clearing.
 */
#include "Checks.h"
#include "../src/MinHeap.h"

// Purpose: verify heap operations on an unordered sequence of integers.
// Input: None.
// Output: 0 if every check passes, 1 otherwise.
int main() {
    Checks checks;
    MinHeap<int> heap;
    const int values[] = {3, 1, 2, 3, 1, 2};
    const int expected[] = {1, 1, 2, 2, 3, 3};
    checks.expect("empty initially", heap.isEmpty(), true);
    checks.expect("empty size", heap.size(), 0);
    heap.insert(7);
    if (!checks.expect("single-element size", heap.size(), 1)) return checks.finish();
    checks.expect("single-element peek", heap.peek(), 7);
    checks.expect("single-element extraction", heap.extractMin(), 7);
    checks.expect("empty after removing the only element", heap.isEmpty(), true);
    for (int value : values) heap.insert(value);
    if (!checks.expect("size after insertions", heap.size(), 6)) return checks.finish();
    checks.expect("peek", heap.peek(), 1);
    checks.expect("peek preserves size", heap.size(), 6);
    for (int value : expected) checks.expect("extract minimum", heap.extractMin(), value);
    checks.expect("empty after extraction", heap.isEmpty(), true);
    heap.insert(7);
    heap.clear();
    checks.expect("clear removes contents", heap.size(), 0);
    return checks.finish();
}
