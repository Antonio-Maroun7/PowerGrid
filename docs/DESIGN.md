# PowerGrid system design

**Power Grid & Generator Network in C++**

**CSIS217 — Advanced Data Structures · Fall 2026**

**Antonio Maroun and George Frangieh**

## Data model

| Item | Class or struct | Fields with names and types | Links to other items | Storage location |
|---|---|---|---|---|
| GridNode | struct GridNode | std::string id, name; char type; long long capacity, load; bool up, energized; GridNode* parent, firstChild, nextSibling; std::vector<Building*> assigned | Parent and sibling/child links form the EDL hierarchy. A transformer lists its assigned buildings. | Individually heap-allocated. Found through Network::gridIndex and reachable from Network::firstPlant. |
| Building | struct Building | std::string id, name; long long load; int numSources; GridNode* sources[3], assignedTo; std::vector<Unit> units | Up to three source transformer pointers in preference order. assignedTo points to the selected transformer, if any. The building stores its units by value. | Individually heap-allocated. Indexed by Network::buildingIndex and listed in buildingsSorted. |
| Unit | struct Unit | std::string name, genId; long long edlAmps, genAmps; int priority; Generator* generator; Building* building; bool servedByGen; UnitState state | Back pointer to the containing building and optional pointer to the subscribed generator. | Stored by value in Building::units. Generators and pending requests hold pointers to these elements. |
| Generator | struct Generator | std::string id, name; long long capacity, used; int served, notServed; bool up; std::vector<Unit*> subscribers | Non-owning list of subscribed units, in building ID order and then unit file order. | Individually heap-allocated. Indexed by Network::generatorIndex and listed in generatorsSorted. |
| Request | struct Request | Unit* unit; int priority, seq; long long amount | Points to the requesting unit. Copied priority and sequence determine heap order. | Stored by value in the temporary MinHeap<Request> vector inside Network::allocateGenerators. |
| Network | class Network | GridNode* firstPlant; BST<GridNode> gridIndex; BST<Building> buildingIndex; BST<Generator> generatorIndex; std::vector<GridNode*> gridSorted; std::vector<Building*> buildingsSorted; std::vector<Generator*> generatorsSorted; int edlCount, genCount, darkCount, unitTotal; bool loaded | Owns grid nodes, buildings, and generators. Its indexes and sorted vectors refer to those objects. | Automatic object in main, with member indexes and vectors. |

## ForestTree, lookup, and heap

- **ForestTree.** firstPlant begins a linked list of plant roots. Each node points to its first child and next sibling, so an arbitrary number of children fit without a child array. Each sibling list is kept in ascending ID order as records are linked. Pre-order visits a node, its children, then its following siblings. Reports indent by four spaces per level and put assigned buildings one level below the transformer.
- **Parent pointer.** Each node also stores its immediate parent. This costs one pointer per node and permits walking from a transformer to its substation and plant in constant time per edge. The current energization and roll-up passes carry information down or sum it up through the child links.
- **BST.** Each custom tree stores string keys and object pointers. Separate trees index grid nodes, buildings, and generators. In-order traversal builds the three sorted views after a successful load. The source array is indexed by choice number from 0 to 2.
- **Min-heap.** Requests live in a vector whose root is at index 0. At index i, the children are at 2i + 1 and 2i + 2. For i greater than 0 the parent is at (i − 1) / 2 with integer division. Insertion sifts up and extraction moves the last item to the root and sifts down. Requests compare by numeric priority, then increasing sequence number. Because subscribers are linked by ascending building ID and unit file order within the building, equal-priority requests preserve that order.

## Object lifetime

Network owns all heap-allocated domain objects. The grid forest provides the deletion walk for grid nodes, while the building and generator indexes contain every accepted object as soon as it is loaded. On clear, Network empties the sorted views, asks the two indexes to delete their values while freeing their index nodes, clears the grid index, and deletes grid nodes through the forest. A normal BST clear frees its own index nodes. Destroying a building also destroys its unit vector. Cross-links and subscriber and assignment vectors contain non-owning pointers. Rejected duplicate building and generator records are deleted immediately.

The loading order is grid, generators, buildings, then units. If any file cannot be opened, cleanup uses the indexes and forest even though the sorted views have yet to be built. The same cleanup runs before a reload and during destruction. It resets the forest root, index roots and counts, view sizes, unit counts, and loaded flag.

The grid, buildings, and generators are individually allocated, so moving a pointer inside an index or sorted view leaves the pointed-to object in place. Units are inserted by value into their building vectors. The program waits for every insertion to finish before taking unit addresses and adding them to subscriber lists. Supply computations leave the unit vector sizes fixed. Heap growth moves Request objects, which contain pointers to the stable units.

## Supply and restoration

1. **Energization.** Walk the forest in pre-order. Each node combines its UP flag with the energized state passed from its parent. Roots receive true as the parent state.
2. **Transformer assignment.** Reset loads, assigned lists, and previous building assignments. In three rounds, check the source for that round for each still-unassigned building in ID order. Compare building demand with an energized transformer's remaining capacity, then record the assignment and add the load if it fits. Build the sorted assigned lists in one final ID-ordered pass. Amperages use `long long` because total demand at a building, substation, or plant can exceed the 32-bit range.
3. **Generator allocation.** Reset unit service flags and generator counters. For each UP generator, scan subscribers, enqueue requests from buildings without EDL, then extract and process requests until the heap is empty. Allocate the whole subscribed amount if it fits. Count a refusal when it does not fit and continue with the remaining requests.
4. **Unit states.** Count each unit as EDL if its building has a transformer, GEN if it was served by a generator, or DARK otherwise. Roll up transformer loads after the four steps by summing children in post-order to compute substation and plant loads. An upstream load above capacity produces an overload warning.

Critical analysis starts with the current UP/DOWN flags. For each UP element it temporarily clears the flag, recomputes supply, records the total DARK units, and restores the flag. Already-DOWN flags are left in place. A final recomputation restores loads, assignment vectors, generator statistics, and unit states from the original flags. Insertion sort ranks results by descending DARK count and ascending ID for ties. The report outputs the first five results or reports that no element is UP.

## Time and space complexity

Let N be grid nodes, B buildings, U units, G generators, and H the grid depth (three on valid input). Let S be the number of subscriber links scanned across UP generators, Rg the heap requests for generator g, and Rmax the maximum Rg. Assume string ID comparisons and heap item copies have constant cost. Text parsing and output additionally depend on the amount of text processed.

| Operation | Time | Space |
|---|---|---|
| BST search or insertion, n keys and height h | O(h), with O(log n) for a balanced tree and O(n) in the worst case | O(1) working space; O(n) storage for index nodes and keys |
| BST in-order traversal | O(n) | O(h) recursion and O(n) output pointers |
| Heap insertion, k current requests | O(log k) amortized including vector growth | O(1) for sift-up, plus vector storage for the requests |
| Heap extraction | O(log k) | O(1) for sift-down |
| Heap size, isEmpty, peek | O(1) | O(1) |
| Energization and load roll-up | O(N) for each traversal | O(H) recursion |
| Reset grid loads and assigned lists | O(N + B) upper bound, including clearing up to B pointer entries | O(H) recursion |
| Transformer assignment after grid reset | O(B) amortized, including final list appends | At most B live assignment pointers and O(1) other temporary space |
| Generator allocation | O(B + U + G + S + Σ Rg log(Rg + 1)), including resets, scans, and both heap operations | O(Rmax) temporary space |
| Unit states and counts | O(B + U) | O(1) temporary space |
| Full supply recomputation | O(N + B + U + G + S + Σ Rg log(Rg + 1)) | O(H + Rmax) working space in addition to the stored lists |
| Critical analysis, E UP elements | O(N + G + (E + 1) × C + E²), where C bounds one supply recomputation | O(E) ranking records plus the working space for one recomputation |

Insertion into a sorted sibling list scans siblings. Across loading, a sibling group with d elements can take O(d²) total linking time. BST insertions and lookups take O(h) per operation during loading, including parent lookups, the up-to-three source lookups per building, building lookup for each unit, and generator lookup when linking each subscribed unit. Building the three sorted views is linear in their indexed counts.

Domain objects, units, subscribers, indexes, and sorted views use O(N + B + U + G) live entries. This includes up to one subscriber pointer per unit. Transformer assignment vectors retain capacity across recomputations, so their total reserved storage can exceed the live count of B, depending on the largest list each transformer has held. With T transformers, their combined retained capacity can reach O(B × T) across different failure states. Sorted view vectors can also retain capacity across reloads. Cleanup walks O(N + B + U + G) live objects and entries with stack space bounded by the larger of H and the tallest index. The status report scans O(N + B + U + G) entries, and the network report scans O(N + B + G) entries with O(H) traversal stack, excluding the output streams.
