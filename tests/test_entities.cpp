/*
 * Project: Power Grid & Generator Network in C++
 * Course: CSIS217 - Advanced Data Structures
 * Authors: Antonio Maroun, George Frangieh
 * Date: December 2026
 * File: test_entities.cpp
 * Description: Checks entity defaults, hierarchy links, and generator request ordering.
 */
#include "Checks.h"
#include "../src/Entities.h"
#include "../src/MinHeap.h"

// Purpose: verify initial entity state and priority ties by sequence.
// Input: None.
// Output: 0 if every check passes, 1 otherwise.
int main() {
    Checks checks;
    GridNode plant("P01", "Zouk Plant", 1000);
    GridNode sub("S01", "Achrafieh Sub", 600);
    GridNode trans("T01", "Sassine 1", 300);
    plant.firstChild = &sub;
    sub.parent = &plant;
    sub.firstChild = &trans;
    trans.parent = &sub;
    checks.expect("parent links", trans.parent == &sub && sub.parent == &plant, true);
    checks.expect("substation type", sub.type, 'S');
    checks.expect("new grid node", trans.up && !trans.energized && trans.load == 0, true);
    Building building("B01", "House");
    checks.expect("building starts unassigned", building.assignedTo == nullptr, true);
    checks.expect("empty source slots", building.numSources == 0 && building.sources[0] == nullptr
                  && building.sources[1] == nullptr && building.sources[2] == nullptr, true);
    Generator generator("G01", "Generator", 20);
    checks.expect("new generator", generator.up && generator.used == 0 && generator.served == 0
                  && generator.notServed == 0 && generator.subscribers.empty(), true);
    Unit unit;
    checks.expect("new unit", unit.state == STATE_DARK && unit.generator == nullptr
                  && unit.building == nullptr && !unit.servedByGen, true);

    MinHeap<Request> heap;
    heap.insert(Request{nullptr, 3, 10, 2});
    heap.insert(Request{nullptr, 1, 10, 1});
    heap.insert(Request{nullptr, 3, 10, 0});
    heap.insert(Request{nullptr, 2, 10, 3});
    const int expected[] = {1, 3, 0, 2};
    if (checks.expect("request count", heap.size(), 4)) {
        for (int seq : expected) checks.expect("request sequence", heap.extractMin().seq, seq);
    }
    return checks.finish();
}
