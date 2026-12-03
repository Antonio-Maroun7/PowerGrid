/*
 * Project: Power Grid & Generator Network in C++
 * Course: CSIS217 - Advanced Data Structures
 * Authors: Antonio Maroun, George Frangieh
 * Date: December 2026
 * File: test_bst.cpp
 * Description: Checks BST lookup, traversal, duplicate keys, and reuse after clearing.
 */
#include "Checks.h"
#include "../src/BST.h"

// Purpose: verify the BST with keys inserted out of order.
// Input: None.
// Output: 0 if every check passes, 1 otherwise.
int main() {
    Checks checks;
    BST<std::string> tree;
    std::string plant = "Zouk Plant", sub = "Achrafieh Sub", transformer = "Sassine 1";
    checks.expect("insert middle", tree.insert("S01", &sub), true);
    checks.expect("insert smaller", tree.insert("P01", &plant), true);
    checks.expect("insert larger", tree.insert("T01", &transformer), true);
    checks.expect("known key", tree.find("P01") == &plant, true);
    checks.expect("missing key", tree.find("X99") == nullptr, true);
    checks.expect("duplicate key", tree.insert("P01", &sub), false);
    checks.expect("duplicate preserves pointer", tree.find("P01") == &plant, true);
    checks.expect("size", tree.size(), 3);

    std::vector<std::string*> sorted;
    const std::vector<std::string*> expected{&plant, &sub, &transformer};
    tree.toSortedVector(sorted);
    checks.expect("in-order traversal", sorted == expected, true);
    tree.clear();
    checks.expect("size after clear", tree.size(), 0);
    checks.expect("key absent after clear", tree.find("P01") == nullptr, true);
    tree.toSortedVector(sorted);
    checks.expect("empty traversal clears output", sorted.empty(), true);
    checks.expect("reuse after clear", tree.insert("S01", &sub), true);
    return checks.finish();
}
