/*
 * Project : Power Grid & Generator Network in C++ (CSIS217 - Advanced Data Structures)
 * Authors : <Antonio Maroun>, <George Farngieh>
 * Date    : December 2026
 * File    : Network.cpp
 *
 * Implementation of the Network class: loading, the 4-step supply computation,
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

// Purpose : build an empty network.
Network::Network()
    : firstPlant(nullptr), edlCount(0), genCount(0), darkCount(0), unitTotal(0), loaded(false) {}

// Purpose : free every item owned by the network.
Network::~Network() { clear(); }

// Purpose : delete every node of a forest (each node, its children, its next siblings).
// Input   : first = first node of a sibling list.   Output: none.
void Network::deleteTree(GridNode* first) {
    GridNode* cur = first;
    while (cur != nullptr) {
        GridNode* next = cur->nextSibling;
        deleteTree(cur->firstChild);
        delete cur;
        cur = next;
    }
}

// Purpose : delete all items and empty all structures (used before a reload).
// Input   : none.   Output: none.
void Network::clear() {
    deleteTree(firstPlant);
    firstPlant = nullptr;
    for (size_t i = 0; i < buildingsSorted.size(); i++) delete buildingsSorted[i];
    for (size_t i = 0; i < generatorsSorted.size(); i++) delete generatorsSorted[i];
    gridIndex.clear();
    buildingIndex.clear();
    generatorIndex.clear();
    gridSorted.clear();
    buildingsSorted.clear();
    generatorsSorted.clear();
    edlCount = genCount = darkCount = unitTotal = 0;
    loaded = false;
}

// =====================================================================
//  Loading
// =====================================================================

// Purpose : remove a trailing '\r' (files saved on Windows) and surrounding spaces.
// Input   : line read from a file.   Output: cleaned line.
std::string Network::cleanLine(const std::string& line) {
    size_t start = 0, end = line.size();
    while (start < end && (line[start] == ' ' || line[start] == '\t')) start++;
    while (end > start && (line[end - 1] == '\r' || line[end - 1] == ' ' || line[end - 1] == '\t')) end--;
    return line.substr(start, end - start);
}

// Purpose : split a line on a separator ('|' or ',').
// Input   : line, sep.   Output: vector of the fields (each cleaned).
std::vector<std::string> Network::split(const std::string& line, char sep) {
    std::vector<std::string> fields;
    std::stringstream ss(line);
    std::string field;
    while (std::getline(ss, field, sep)) fields.push_back(cleanLine(field));
    return fields;
}

// Purpose : attach child under parent, keeping the children in ascending ID order.
//           (With parent == nullptr the child is a plant, added to the top-level list.)
// Input   : parent (or nullptr), child.   Output: none.  Cost: O(number of siblings).
void Network::addChildSorted(GridNode* parent, GridNode* child) {
    GridNode** link = (parent == nullptr) ? &firstPlant : &(parent->firstChild);
    while (*link != nullptr && (*link)->id < child->id) link = &((*link)->nextSibling);
    child->nextSibling = *link;
    *link = child;
    child->parent = parent;
}

// Purpose : read grid.txt  (ID|PARENT|CAPACITY|NAME). Parents come before children.
// Input   : path of the file.   Output: false if the file cannot be opened.
bool Network::readGrid(const std::string& path) {
    std::ifstream in(path.c_str());
    if (!in) return false;
    std::string line;
    while (std::getline(in, line)) {
        line = cleanLine(line);
        if (line.empty()) continue;
        std::vector<std::string> f = split(line, '|');
        if (f.size() < 4) continue;
        GridNode* node = new GridNode(f[0], f[3], std::stoi(f[2]));
        GridNode* parent = (f[1] == "-") ? nullptr : gridIndex.find(f[1]);   // O(log n) lookup
        addChildSorted(parent, node);
        gridIndex.insert(node->id, node);
    }
    return true;
}

// Purpose : read generators.txt  (ID|CAPACITY|NAME).
// Input   : path.   Output: false if the file cannot be opened.
bool Network::readGenerators(const std::string& path) {
    std::ifstream in(path.c_str());
    if (!in) return false;
    std::string line;
    while (std::getline(in, line)) {
        line = cleanLine(line);
        if (line.empty()) continue;
        std::vector<std::string> f = split(line, '|');
        if (f.size() < 3) continue;
        Generator* g = new Generator(f[0], f[2], std::stoi(f[1]));
        if (!generatorIndex.insert(g->id, g)) delete g;   // ignore a duplicate ID
    }
    return true;
}

// Purpose : read buildings.txt  (ID|NAME|T1,T2,T3). Sources become pointers to transformers.
// Input   : path.   Output: false if the file cannot be opened.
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
    return true;
}

// Purpose : read units.txt  (BUILDING|UNIT|EDL_AMPS|GEN|GEN_AMPS|PRIORITY).
//           Each unit is appended to its building's vector and added to its load.
// Input   : path.   Output: false if the file cannot be opened.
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
        u.edlAmps = std::stoi(f[2]);
        u.genId = f[3];
        u.genAmps = std::stoi(f[4]);
        u.priority = std::stoi(f[5]);
        b->units.push_back(u);
        b->load += u.edlAmps;
        unitTotal++;
    }
    return true;
}

// Purpose : after all files are read, take the sorted lists and set the pointers
//           unit -> building, unit -> generator and generator -> subscribers.
//           Done only now because a vector may move its elements while it grows,
//           so pointers to units are taken once the vectors are final.
// Input   : none.   Output: none.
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

// Purpose : option 1 - read the 4 files of a folder, build everything, compute the supply.
// Input   : folder (empty = current folder), msg = stream for messages.
// Output  : true on success.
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

// TEMPORARY - delete these 2 lines in Step 6
void Network::computeSupply() {}