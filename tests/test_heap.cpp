#include <iostream>
#include "../src/MinHeap.h"

int main() {
    MinHeap<int> heap;
    int values[] = {3, 1, 2, 3, 1, 2};
    for (int i = 0; i < 6; i++) heap.insert(values[i]);

    std::cout << "size = " << heap.size() << "\n";   // size = 6
    while (!heap.isEmpty()) std::cout << heap.extractMin() << " ";
    std::cout << "\n";                               // 1 1 2 2 3 3
    return 0;
}