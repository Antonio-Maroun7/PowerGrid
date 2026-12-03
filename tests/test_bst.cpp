#include <iostream>
#include <string>
#include <vector>
#include "../src/BST.h"

int main() {
    BST<std::string> tree;
    std::string a = "Zouk Plant", b = "Achrafieh Sub", c = "Sassine 1";
    tree.insert("S01", &b);
    tree.insert("P01", &a);
    tree.insert("T01", &c);

    std::cout << *tree.find("P01") << "\n";              // Zouk Plant
    std::cout << (tree.find("X99") == nullptr) << "\n";  // 1 (not found)
    std::cout << tree.insert("P01", &a) << "\n";         // 0 (duplicate refused)

    std::vector<std::string*> sorted;
    tree.toSortedVector(sorted);
    for (size_t i = 0; i < sorted.size(); i++) std::cout << *sorted[i] << " | ";
    std::cout << "\n";   // Zouk Plant | Achrafieh Sub | Sassine 1 |
    return 0;
}