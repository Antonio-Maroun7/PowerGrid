/*
 * Project: Power Grid & Generator Network in C++
 * Course: CSIS217 - Advanced Data Structures
 * Authors: Antonio Maroun, George Frangieh
 * Date: December 2026
 * File: Network.cpp
 * Description: Implementation of the Network class: loading, the 4-step supply computation,
 * failures / restores, reports and the critical element analysis.
 */
#include "Network.h"
#include "MinHeap.h"
#include <fstream>
#include <sstream>
#include <iostream>

// =====================================================================
//  Construction / destruction
// =====================================================================

// Purpose: build an empty network.
// Input: None.
// Output: None.
Network::Network()
    : firstPlant(nullptr), edlCount(0), genCount(0), darkCount(0), unitTotal(0), loaded(false) {}

// Purpose: free every item owned by the network.
// Input: None.
// Output: None.
Network::~Network() { clear(); }

// Purpose: delete every node of a forest (each node, its children, its next siblings).
// Input: first = first node of a sibling list.
// Output: None.
void Network::deleteTree(GridNode* first) {
    GridNode* cur = first;
    while (cur != nullptr) {
        GridNode* next = cur->nextSibling;
        deleteTree(cur->firstChild);
        delete cur;
        cur = next;
    }
}

// Purpose: delete all items and empty all structures (used before a reload).
// Input: None.
// Output: None.
void Network::clear() {
    gridSorted.clear();
    buildingsSorted.clear();
    generatorsSorted.clear();
    // The indexes receive objects as their files are read, before the sorted views exist.
    generatorIndex.clear(true);
    buildingIndex.clear(true);
    gridIndex.clear();  // Each grid node is deleted by walking the forest.
    deleteTree(firstPlant);
    firstPlant = nullptr;
    edlCount = genCount = darkCount = unitTotal = 0;
    loaded = false;
}

// =====================================================================
//  Loading
// =====================================================================

// Purpose: remove a trailing '\r' (files saved on Windows) and surrounding spaces.
// Input: line read from a file.
// Output: cleaned line.
std::string Network::cleanLine(const std::string& line) {
    size_t start = 0, end = line.size();
    while (start < end && (line[start] == ' ' || line[start] == '\t')) start++;
    while (end > start && (line[end - 1] == '\r' || line[end - 1] == ' ' || line[end - 1] == '\t')) end--;
    return line.substr(start, end - start);
}

// Purpose: split a line on a separator ('|' or ',').
// Input: line, sep.
// Output: vector of the fields (each cleaned).
std::vector<std::string> Network::split(const std::string& line, char sep) {
    std::vector<std::string> fields;
    std::stringstream ss(line);
    std::string field;
    while (std::getline(ss, field, sep)) fields.push_back(cleanLine(field));
    return fields;
}

// Purpose: attach child under parent, keeping the children in ascending ID order.
//           (With parent == nullptr the child is a plant, added to the top-level list.)
// Input: parent (or nullptr), child.
// Output: None.  Cost: O(number of siblings).
void Network::addChildSorted(GridNode* parent, GridNode* child) {
    GridNode** link = (parent == nullptr) ? &firstPlant : &(parent->firstChild);
    while (*link != nullptr && (*link)->id < child->id) link = &((*link)->nextSibling);
    child->nextSibling = *link;
    *link = child;
    child->parent = parent;
}

// Purpose: read grid.txt  (ID|PARENT|CAPACITY|NAME). Parents come before children.
// Input: path of the file.
// Output: true if the file was read successfully.
bool Network::readGrid(const std::string& path) {
    std::ifstream in(path.c_str());
    if (!in) return false;
    std::string line;
    while (std::getline(in, line)) {
        line = cleanLine(line);
        if (line.empty()) continue;
        std::vector<std::string> f = split(line, '|');
        if (f.size() < 4) continue;
        GridNode* node = new GridNode(f[0], f[3], std::stoll(f[2]));
        GridNode* parent = (f[1] == "-") ? nullptr : gridIndex.find(f[1]);
        addChildSorted(parent, node);
        gridIndex.insert(node->id, node);
    }
    return !in.bad();
}

// Purpose: read generators.txt  (ID|CAPACITY|NAME).
// Input: path.
// Output: true if the file was read successfully.
bool Network::readGenerators(const std::string& path) {
    std::ifstream in(path.c_str());
    if (!in) return false;
    std::string line;
    while (std::getline(in, line)) {
        line = cleanLine(line);
        if (line.empty()) continue;
        std::vector<std::string> f = split(line, '|');
        if (f.size() < 3) continue;
        Generator* g = new Generator(f[0], f[2], std::stoll(f[1]));
        if (!generatorIndex.insert(g->id, g)) delete g;   // ignore a duplicate ID
    }
    return !in.bad();
}

// Purpose: read buildings.txt  (ID|NAME|T1,T2,T3). Sources become pointers to transformers.
// Input: path.
// Output: true if the file was read successfully.
bool Network::readBuildings(const std::string& path) {
    std::ifstream in(path.c_str());
    if (!in) return false;
    std::string line;
    while (std::getline(in, line)) {
        line = cleanLine(line);
        if (line.empty()) continue;
        std::vector<std::string> f = split(line, '|');
        if (f.size() < 3) continue;
        Building* b = new Building(f[0], f[1]);
        std::vector<std::string> src = split(f[2], ',');
        for (size_t i = 0; i < src.size() && b->numSources < 3; i++) {
            GridNode* t = gridIndex.find(src[i]);
            if (t != nullptr) b->sources[b->numSources++] = t;
        }
        if (!buildingIndex.insert(b->id, b)) delete b;
    }
    return !in.bad();
}

// Purpose: read units.txt  (BUILDING|UNIT|EDL_AMPS|GEN|GEN_AMPS|PRIORITY).
//           Each unit is appended to its building's vector and added to its load.
// Input: path.
// Output: true if the file was read successfully.
bool Network::readUnits(const std::string& path) {
    std::ifstream in(path.c_str());
    if (!in) return false;
    std::string line;
    while (std::getline(in, line)) {
        line = cleanLine(line);
        if (line.empty()) continue;
        std::vector<std::string> f = split(line, '|');
        if (f.size() < 6) continue;
        Building* b = buildingIndex.find(f[0]);
        if (b == nullptr) continue;
        Unit u;
        u.name = f[1];
        u.edlAmps = std::stoll(f[2]);
        u.genId = f[3];
        u.genAmps = std::stoll(f[4]);
        u.priority = std::stoi(f[5]);
        b->units.push_back(u);
        b->load += u.edlAmps;
        unitTotal++;
    }
    return !in.bad();
}

// Purpose: after all files are read, take the sorted lists and set the pointers
//           unit -> building, unit -> generator and generator -> subscribers.
//           Done only now because a vector may move its elements while it grows,
//           so pointers to units are taken once the vectors are final.
// Input: None.
// Output: None.
void Network::linkAfterLoad() {
    gridIndex.toSortedVector(gridSorted);
    buildingIndex.toSortedVector(buildingsSorted);
    generatorIndex.toSortedVector(generatorsSorted);

    for (size_t i = 0; i < buildingsSorted.size(); i++) {
        Building* b = buildingsSorted[i];
        for (size_t j = 0; j < b->units.size(); j++) {
            Unit* u = &(b->units[j]);
            u->building = b;
            u->generator = (u->genId == "-") ? nullptr : generatorIndex.find(u->genId);
            if (u->generator != nullptr) u->generator->subscribers.push_back(u);
        }
    }
}

// Purpose: option 1 - read the 4 files of a folder, build everything, compute the supply.
// Input: folder (empty = current folder), msg = stream for messages.
// Output: true on success.
bool Network::load(const std::string& folder, std::ostream& msg) {
    clear();
    std::string prefix = folder;
    if (!prefix.empty() && prefix[prefix.size() - 1] != '/' && prefix[prefix.size() - 1] != '\\')
        prefix += "/";

    if (!readGrid(prefix + "grid.txt"))             { msg << "Cannot open " << prefix << "grid.txt\n"; clear(); return false; }
    if (!readGenerators(prefix + "generators.txt")) { msg << "Cannot open " << prefix << "generators.txt\n"; clear(); return false; }
    if (!readBuildings(prefix + "buildings.txt"))   { msg << "Cannot open " << prefix << "buildings.txt\n"; clear(); return false; }
    if (!readUnits(prefix + "units.txt"))           { msg << "Cannot open " << prefix << "units.txt\n"; clear(); return false; }

    linkAfterLoad();
    loaded = true;
    computeSupply();

    int plants = 0, subs = 0, trans = 0;
    for (size_t i = 0; i < gridSorted.size(); i++) {
        if (gridSorted[i]->type == 'P') plants++;
        else if (gridSorted[i]->type == 'S') subs++;
        else trans++;
    }
    msg << "Loaded " << plants << " plants, " << subs << " substations, " << trans
        << " transformers, " << buildingsSorted.size() << " buildings, " << unitTotal
        << " units, " << generatorsSorted.size() << " generators.\n";
    return true;
}

// =====================================================================
//  Supply computation (the 4 steps + load roll-up)
// =====================================================================

// Purpose: Step 1 - a node is energized iff it is UP and its parent is energized.
//           Pre-order walk: O(N) time and O(H) stack for N nodes and depth H.
// Input: first = first node of a sibling list, parentEnergized = state of their parent
//           (true for the plants, which have no parent).
// Output: None.
void Network::energize(GridNode* first, bool parentEnergized) {
    for (GridNode* n = first; n != nullptr; n = n->nextSibling) {
        n->energized = n->up && parentEnergized;
        energize(n->firstChild, n->energized);
    }
}

// Purpose: set every grid node's load to 0 and empty the transformers' building lists.
// Input: first = first node of a sibling list.
// Output: None.
void Network::resetLoads(GridNode* first) {
    for (GridNode* n = first; n != nullptr; n = n->nextSibling) {
        n->load = 0;
        n->assigned.clear();
        resetLoads(n->firstChild);
    }
}

// Purpose: Step 2 - assign buildings to transformers in up to 3 rounds.
//           Round r looks at the r-th source of every still-unassigned building,
//           buildings taken in ascending ID order. Build the report lists in one
//           final ascending-ID pass. O(B) amortized time for B buildings,
//           at most B live assignment pointers, and O(1) other working space.
// Input: None.
// Output: None (sets assignedTo, loads and assigned lists).
void Network::assignBuildings() {
    for (size_t i = 0; i < buildingsSorted.size(); i++) buildingsSorted[i]->assignedTo = nullptr;

    for (int round = 0; round < 3; round++) {
        for (size_t i = 0; i < buildingsSorted.size(); i++) {
            Building* b = buildingsSorted[i];
            if (b->assignedTo != nullptr || round >= b->numSources) continue;
            GridNode* t = b->sources[round];
            if (t->energized && b->load <= t->capacity - t->load) {
                b->assignedTo = t;
                t->load += b->load;
            }
        }
    }

    for (Building* b : buildingsSorted) {
        if (b->assignedTo != nullptr) b->assignedTo->assigned.push_back(b);
    }
}

// Purpose: Step 3 - for each UP generator, put one request per subscribed unit whose
//           building is on generators into a min-heap, then serve them in priority order.
//           A request that does not fit is skipped; a smaller one later may still fit.
//           Time: O(B + U + G + S + sum(Rg * log(Rg + 1))), including resets,
//           S visited subscribers and Rg requests for each generator g.
//           Peak extra space: O(max Rg) because only one heap exists at a time.
// Input: None.
// Output: None (sets servedByGen and the generators' counters).
void Network::allocateGenerators() {
    for (size_t i = 0; i < buildingsSorted.size(); i++)
        for (size_t j = 0; j < buildingsSorted[i]->units.size(); j++)
            buildingsSorted[i]->units[j].servedByGen = false;

    for (size_t g = 0; g < generatorsSorted.size(); g++) {
        Generator* gen = generatorsSorted[g];
        gen->used = gen->served = gen->notServed = 0;
        if (!gen->up) continue;                       // a DOWN generator serves nobody

        MinHeap<Request> heap;
        int seq = 0;
        for (size_t k = 0; k < gen->subscribers.size(); k++) {
            Unit* u = gen->subscribers[k];
            if (u->building->assignedTo == nullptr) {  // building is on generators
                Request r;
                r.unit = u;
                r.priority = u->priority;
                r.amount = u->genAmps;
                r.seq = seq++;
                heap.insert(r);
            }
        }

        long long remaining = gen->capacity;
        while (!heap.isEmpty()) {
            Request r = heap.extractMin();
            if (r.amount <= remaining) {
                remaining -= r.amount;
                r.unit->servedByGen = true;
                gen->used += r.amount;
                gen->served++;
            } else {
                gen->notServed++;
            }
        }
    }
}

// Purpose: Step 4 - give every unit exactly one state (EDL, GEN or DARK) and count them.
// Input: None.
// Output: None (sets state, edlCount, genCount, darkCount).
void Network::setUnitStates() {
    edlCount = genCount = darkCount = 0;
    for (size_t i = 0; i < buildingsSorted.size(); i++) {
        Building* b = buildingsSorted[i];
        for (size_t j = 0; j < b->units.size(); j++) {
            Unit& u = b->units[j];
            if (b->assignedTo != nullptr)  { u.state = STATE_EDL;  edlCount++; }
            else if (u.servedByGen)        { u.state = STATE_GEN;  genCount++; }
            else                           { u.state = STATE_DARK; darkCount++; }
        }
    }
}

// Purpose: load roll-up (post-order): substation = sum of its transformers,
//           plant = sum of its substations. Transformer loads come from step 2.
//           Across all plants: O(N) time and O(H) stack for N nodes and depth H.
// Input: node = a grid node.
// Output: the node's load.
long long Network::rollUpLoads(GridNode* node) {
    if (node->type == 'T') return node->load;
    long long sum = 0;
    for (GridNode* c = node->firstChild; c != nullptr; c = c->nextSibling) sum += rollUpLoads(c);
    node->load = sum;
    return sum;
}

// Purpose: recompute the whole supply state from scratch (steps 1-4 + roll-up).
//           Time: O(N + B + U + G + S + sum(Rg * log(Rg + 1))).
//           Working space: O(H + max Rg) besides the stored assignment lists.
// Input: None.
// Output: None.
void Network::computeSupply() {
    if (!loaded) return;
    energize(firstPlant, true);        // step 1
    resetLoads(firstPlant);
    assignBuildings();                 // step 2
    allocateGenerators();              // step 3
    setUnitStates();                   // step 4
    for (GridNode* p = firstPlant; p != nullptr; p = p->nextSibling) rollUpLoads(p);
}


// =====================================================================
//  Fail / restore
// =====================================================================

// Purpose: options 2 and 3 - set a plant, substation, transformer or generator UP or DOWN.
//           The caller recomputes the supply state afterwards.
// Input: id = element ID, up = new status.
// Output: -1 if no such failable element, 0 if it was already in that status, 1 if changed.
int Network::setStatus(const std::string& id, bool up) {
    GridNode* node = gridIndex.find(id);
    if (node != nullptr) {
        if (node->up == up) return 0;
        node->up = up;
        return 1;
    }
    Generator* g = generatorIndex.find(id);
    if (g != nullptr) {
        if (g->up == up) return 0;
        g->up = up;
        return 1;
    }
    return -1;
}

// =====================================================================
//  Output
// =====================================================================

// Purpose: the one-line summary printed after options 1, 2 and 3.
// Input: out = stream.
// Output: None.
void Network::printSummaryLine(std::ostream& out) const {
    out << "EDL: " << edlCount << " units | GEN: " << genCount
        << " units | DARK: " << darkCount << " units\n";
}

// Purpose: status word of a grid node: UP, UP (not energized) or DOWN.
// Input: node.
// Output: the word.
std::string Network::statusWord(const GridNode* node) {
    if (!node->up) return "DOWN";
    if (!node->energized) return "UP (not energized)";
    return "UP";
}

// Purpose: option 4 - counts, DOWN elements, OVERLOADED nodes, DARK units by priority.
// Input: out = stream (screen or status.txt).
// Output: None.
void Network::writeStatus(std::ostream& out) const {
    out << "EDL: " << edlCount << " | GEN: " << genCount << " | DARK: " << darkCount
        << " | TOTAL: " << unitTotal << "\n";

    // DOWN: grid nodes (ascending ID) then generators (ascending ID)
    out << "DOWN:";
    bool any = false;
    for (size_t i = 0; i < gridSorted.size(); i++)
        if (!gridSorted[i]->up) { out << (any ? ", " : " ") << gridSorted[i]->id; any = true; }
    for (size_t i = 0; i < generatorsSorted.size(); i++)
        if (!generatorsSorted[i]->up) { out << (any ? ", " : " ") << generatorsSorted[i]->id; any = true; }
    if (!any) out << " none";
    out << "\n";

    // OVERLOADED: substations and plants whose load exceeds their capacity
    out << "OVERLOADED:";
    any = false;
    for (size_t i = 0; i < gridSorted.size(); i++) {
        GridNode* n = gridSorted[i];
        if (n->type != 'T' && n->load > n->capacity) { out << (any ? ", " : " ") << n->id; any = true; }
    }
    if (!any) out << " none";
    out << "\n";

    // DARK units sorted by priority (1, then 2, then 3); inside a priority by
    // building ID then file order. Three passes take O(B + U) time.
    out << "DARK UNITS:";
    if (darkCount == 0) out << " none";
    out << "\n";
    for (int p = 1; p <= 3; p++)
        for (size_t i = 0; i < buildingsSorted.size(); i++) {
            const Building* b = buildingsSorted[i];
            for (size_t j = 0; j < b->units.size(); j++) {
                const Unit& u = b->units[j];
                if (u.state == STATE_DARK && u.priority == p)
                    out << "    " << b->id << " " << u.name << " " << u.priority << "\n";
            }
        }
}

// Purpose: print the grid forest in pre-order, 4 spaces per level, with the buildings
//           assigned under each transformer.
// Input: out, first = first node of a sibling list, level = depth (0 for plants).
// Output: None.
void Network::printTree(std::ostream& out, GridNode* first, int level) const {
    for (GridNode* n = first; n != nullptr; n = n->nextSibling) {
        std::string indent(level * 4, ' ');
        out << indent << n->id << " " << n->name << " | " << statusWord(n)
            << " | load " << n->load << "/" << n->capacity;
        if (n->type != 'T' && n->load > n->capacity) out << " | OVERLOADED";
        out << "\n";
        if (n->type == 'T') {
            for (size_t i = 0; i < n->assigned.size(); i++)
                out << indent << "    " << n->assigned[i]->id << " " << n->assigned[i]->name
                    << " | " << n->assigned[i]->load << " A\n";
        }
        printTree(out, n->firstChild, level + 1);
    }
}

// Purpose: option 5 - the whole network (tree, buildings on generators, generators).
// Input: out = stream (network.txt).
// Output: None.
void Network::writeNetwork(std::ostream& out) const {
    printTree(out, firstPlant, 0);

    out << "BUILDINGS ON GENERATORS:";
    bool any = false;
    for (size_t i = 0; i < buildingsSorted.size(); i++)
        if (buildingsSorted[i]->assignedTo == nullptr) {
            if (!any) out << "\n";
            out << "    " << buildingsSorted[i]->id << " " << buildingsSorted[i]->name
                << " | " << buildingsSorted[i]->load << " A\n";
            any = true;
        }
    if (!any) out << " none\n";

    out << "GENERATORS:\n";
    for (size_t i = 0; i < generatorsSorted.size(); i++) {
        const Generator* g = generatorsSorted[i];
        out << g->id << " " << g->name << " | " << (g->up ? "UP" : "DOWN")
            << " | used " << g->used << "/" << g->capacity
            << " | served " << g->served << " | not served " << g->notServed << "\n";
    }
}

// Purpose: option 6 - fail each UP element alone, count DARK units, restore it,
//           rank (most DARK first, ties by ID ascending) and print the top 5.
//           With E UP elements, time is O(N + G + (E + 1) * C + E^2), where
//           C bounds one supply recomputation. Space: O(E) results plus the
//           working space for one recomputation.
// Input: out = stream (screen or critical.txt).
// Output: None.
void Network::criticalAnalysis(std::ostream& out) {
    // One result per tested element.
    struct Result { std::string id; std::string name; int dark; };
    std::vector<Result> results;

    for (size_t i = 0; i < gridSorted.size(); i++) {
        GridNode* n = gridSorted[i];
        if (!n->up) continue;
        n->up = false;
        computeSupply();
        Result r; r.id = n->id; r.name = n->name; r.dark = darkCount;
        results.push_back(r);
        n->up = true;
    }
    for (size_t i = 0; i < generatorsSorted.size(); i++) {
        Generator* g = generatorsSorted[i];
        if (!g->up) continue;
        g->up = false;
        computeSupply();
        Result r; r.id = g->id; r.name = g->name; r.dark = darkCount;
        results.push_back(r);
        g->up = true;
    }
    computeSupply();   // back to exactly the state before the analysis

    // Insertion sort: more DARK units first, ties broken by ascending ID.
    for (size_t i = 1; i < results.size(); i++) {
        Result key = results[i];
        int j = (int)i - 1;
        while (j >= 0 && (results[j].dark < key.dark ||
                          (results[j].dark == key.dark && results[j].id > key.id))) {
            results[j + 1] = results[j];
            j--;
        }
        results[j + 1] = key;
    }

    size_t top = results.size() < 5 ? results.size() : 5;
    if (top == 0) out << "No element is UP.\n";
    for (size_t i = 0; i < top; i++)
        out << (i + 1) << ". " << results[i].id << " " << results[i].name << ": "
            << results[i].dark << " DARK units\n";
}
