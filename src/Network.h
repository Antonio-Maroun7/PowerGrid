/*
 * Project: Power Grid & Generator Network in C++
 * Course: CSIS217 - Advanced Data Structures
 * Authors: Antonio Maroun, George Frangieh
 * Date: December 2026
 * File: Network.h
 * Description: The Network class owns every item (grid nodes, buildings, generators),
 * links them, computes the supply state and writes the reports.
 *
 * Storage:
 *   - grid tree   : ForestTree (first-child / next-sibling), entry = firstPlant
 *   - ID lookup   : three BSTs keyed by ID (grid nodes, buildings, generators)
 *   - sorted lists: grid nodes, buildings and generators in ascending ID order,
 *                   taken once from the BSTs after loading
 */
#ifndef NETWORK_H
#define NETWORK_H

#include <string>
#include <vector>
#include <iostream>
#include "Entities.h"
#include "BST.h"

class Network {
private:
    GridNode* firstPlant;               // first plant of the forest (top-level siblings)
    BST<GridNode> gridIndex;            // ID -> grid node
    BST<Building> buildingIndex;        // ID -> building
    BST<Generator> generatorIndex;      // ID -> generator

    std::vector<GridNode*> gridSorted;          // all grid nodes, ascending ID
    std::vector<Building*> buildingsSorted;     // all buildings, ascending ID
    std::vector<Generator*> generatorsSorted;   // all generators, ascending ID

    int edlCount, genCount, darkCount;  // unit counts of the last computation
    int unitTotal;                      // number of units loaded
    bool loaded;                        // true after a successful load

    // ---- loading helpers ----
    static std::vector<std::string> split(const std::string& line, char sep);
    static std::string cleanLine(const std::string& line);
    bool readGrid(const std::string& path);
    bool readGenerators(const std::string& path);
    bool readBuildings(const std::string& path);
    bool readUnits(const std::string& path);
    void linkAfterLoad();
    void addChildSorted(GridNode* parent, GridNode* child);

    // ---- supply computation helpers ----
    void energize(GridNode* first, bool parentEnergized);
    void resetLoads(GridNode* first);
    void assignBuildings();
    void allocateGenerators();
    void setUnitStates();
    long long rollUpLoads(GridNode* node);

    // ---- output helpers ----
    static std::string statusWord(const GridNode* node);
    void printTree(std::ostream& out, GridNode* first, int level) const;
    void deleteTree(GridNode* first);

public:
    Network();
    ~Network();

    void clear();
    bool load(const std::string& folder, std::ostream& msg);

    // Purpose: check whether all dataset files have loaded successfully.
    // Input: None.
    // Output: true when a dataset is loaded.
    bool isLoaded() const { return loaded; }

    void computeSupply();
    int setStatus(const std::string& id, bool up);

    void printSummaryLine(std::ostream& out) const;
    void writeStatus(std::ostream& out) const;
    void writeNetwork(std::ostream& out) const;
    void criticalAnalysis(std::ostream& out);

    // Purpose: read the count of units supplied by EDL.
    // Input: None.
    // Output: EDL unit count from the last computation.
    int getEdl() const { return edlCount; }

    // Purpose: read the count of units supplied by private generators.
    // Input: None.
    // Output: GEN unit count from the last computation.
    int getGen() const { return genCount; }

    // Purpose: read the count of units without power.
    // Input: None.
    // Output: DARK unit count from the last computation.
    int getDark() const { return darkCount; }

    // Purpose: prevent constructing a second owner of the network objects.
    // Input: source Network.
    // Output: None (deleted).
    Network(const Network&) = delete;

    // Purpose: prevent sharing ownership of network objects through assignment.
    // Input: source Network.
    // Output: None (deleted).
    Network& operator=(const Network&) = delete;
};

#endif
