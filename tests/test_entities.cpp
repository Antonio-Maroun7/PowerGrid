#include <iostream>
#include "../src/Entities.h"
#include "../src/MinHeap.h"

int main() {
    // A tiny grid: P01 -> S01 -> T01, linked with firstChild / parent
    GridNode plant("P01", "Zouk Plant", 1000);
    GridNode sub("S01", "Achrafieh Sub", 600);
    GridNode trans("T01", "Sassine 1", 300);
    plant.firstChild = &sub;   sub.parent = &plant;
    sub.firstChild = &trans;   trans.parent = &sub;
    std::cout << trans.id << " -> " << trans.parent->id << " -> "
              << trans.parent->parent->id << "\n";          // T01 -> S01 -> P01
    std::cout << "type of S01: " << sub.type << "\n";       // type of S01: S

    // Requests come out by priority, ties by seq (collection order)
    MinHeap<Request> heap;
    int prios[] = {3, 1, 3, 2};
    for (int i = 0; i < 4; i++) {
        Request r;
        r.unit = nullptr; r.priority = prios[i]; r.amount = 10; r.seq = i;
        heap.insert(r);
    }
    while (!heap.isEmpty()) {
        Request r = heap.extractMin();
        std::cout << "p" << r.priority << "/seq" << r.seq << " ";
    }
    std::cout << "\n";                                       // p1/seq1 p2/seq3 p3/seq0 p3/seq2
    return 0;
}