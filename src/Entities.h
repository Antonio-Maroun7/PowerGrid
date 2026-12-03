/*
 * Project: Power Grid & Generator Network in C++
 * Course: CSIS217 - Advanced Data Structures
 * Authors: Antonio Maroun, George Frangieh
 * Date: December 2026
 * File: Entities.h
 * Description: The items of the network: GridNode (plant / substation / transformer),
 * Unit, Building, Generator and Request (the item stored in the min-heap).
 * They are simple structs: the Network class holds the logic.
 */
#ifndef ENTITIES_H
#define ENTITIES_H

#include <string>
#include <vector>

struct Building;   // forward declarations (the structs point to each other)
struct Generator;

// Final state of a unit after the supply computation (step 4).
enum UnitState { STATE_EDL, STATE_GEN, STATE_DARK };

/*
 * GridNode: one node of the EDL grid tree (ForestTree representation).
 *   firstChild  -> its first child (a plant's first substation, ...)
 *   nextSibling -> the next node with the same parent (plants are the
 *                  top-level siblings). Siblings are kept in ascending ID order.
 *   parent      -> added on purpose: it lets us walk up from a node in O(1)
 *                  per level without searching the tree. It costs one pointer per node.
 */
struct GridNode {
    std::string id;          // "P01", "S01", "T01"
    std::string name;        // "Zouk Plant"
    char type;               // 'P', 'S' or 'T' (first letter of the ID)
    long long capacity;      // in amperes
    bool up;                 // status UP (true) or DOWN (false)
    bool energized;          // computed in step 1
    long long load;          // computed: step 2 (transformers) and roll-up (S, P)

    GridNode* parent;        // nullptr for a plant
    GridNode* firstChild;    // nullptr for a transformer
    GridNode* nextSibling;   // nullptr if last child

    std::vector<Building*> assigned;   // transformers only: buildings fed (ascending ID)

    // Purpose: initialize an UP grid node with no links or computed load.
    // Input: i, the nonempty ID, n, the name, and cap, capacity in amperes.
    // Output: None.
    GridNode(const std::string& i, const std::string& n, long long cap)
        : id(i), name(n), type(i[0]), capacity(cap), up(true), energized(false), load(0),
          parent(nullptr), firstChild(nullptr), nextSibling(nullptr) {}
};

/*
 * Unit: an apartment, shop, clinic, elevator or pump inside a building.
 * Stored by value inside its building's vector.
 */
struct Unit {
    std::string name;        // "Clinic", "Apt1" (unique inside its building)
    long long edlAmps;       // demand on the EDL grid
    std::string genId;       // subscribed generator ID, or "-" for none
    Generator* generator;    // link to the subscribed generator (nullptr if none)
    long long genAmps;       // subscribed amount (0 if none)
    int priority;            // 1 = critical, 2 = shared service, 3 = household / shop
    Building* building;      // back link to the building that contains the unit
    bool servedByGen;        // set in step 3
    UnitState state;         // set in step 4

    // Purpose: initialize an unlinked unit before reading its input fields.
    // Input: None.
    // Output: None.
    Unit() : edlAmps(0), generator(nullptr), genAmps(0), priority(3),
             building(nullptr), servedByGen(false), state(STATE_DARK) {}
};

/*
 * Building: not part of the grid tree. It points to 1 to 3 transformers
 * (its sources, in priority order) and owns the list of its units.
 */
struct Building {
    std::string id;          // "B01"
    std::string name;        // "Haddad Bldg"
    long long load;          // sum of the EDL demands of its units
    GridNode* sources[3];    // pointers to the transformer nodes, first = preferred
    int numSources;          // 1 to 3
    std::vector<Unit> units; // the units of the building, in file order
    GridNode* assignedTo;    // transformer chosen in step 2 (nullptr = on generators)

    // Purpose: create a building before attaching its sources and units.
    // Input: i, the building ID, and n, the name.
    // Output: None.
    Building(const std::string& i, const std::string& n)
        : id(i), name(n), load(0), numSources(0), assignedTo(nullptr) {
        sources[0] = sources[1] = sources[2] = nullptr;
    }
};

/*
 * Generator: a private neighborhood generator. It keeps the list of the units
 * subscribed to it, so step 3 does not have to scan all buildings.
 */
struct Generator {
    std::string id;                 // "G01"
    std::string name;               // "Abou Tony"
    long long capacity;             // in amperes
    bool up;                        // status
    long long used;                 // sum of the amounts served (step 3)
    int served;                     // number of units served
    int notServed;                  // number of requests refused
    std::vector<Unit*> subscribers; // units subscribed (building ID order, then file order)

    // Purpose: initialize an UP generator with zero usage and no subscribers.
    // Input: i, the generator ID, n, the name, and cap, capacity in amperes.
    // Output: None.
    Generator(const std::string& i, const std::string& n, long long cap)
        : id(i), name(n), capacity(cap), up(true), used(0), served(0), notServed(0) {}
};

/*
 * Request: the item placed in the min-heap in step 3.
 * It represents one subscribed unit and carries its subscribed amount.
 * Order: lower priority number first; among equal priorities, the order in
 * which the requests were collected (building ID, then unit order in the file).
 */
struct Request {
    Unit* unit;       // the unit asking for power
    int priority;     // copy of the unit's priority (the heap key)
    long long amount; // subscribed amount (GEN_AMPS)
    int seq;          // collection order, used to break ties

    // Purpose: order requests by priority, then by collection sequence.
    // Input: other, the request to compare with.
    // Output: true if this request precedes the other.
    bool operator<(const Request& other) const {
        if (priority != other.priority) return priority < other.priority;
        return seq < other.seq;
    }
};

#endif
