# PowerGrid

**Power Grid & Generator Network in C++**

**CSIS217 — Advanced Data Structures · Fall 2026**

**Antonio Maroun and George Frangieh**

PowerGrid simulates how an EDL distribution grid and private generators supply a neighborhood. The program assigns whole buildings to transformers, allocates generator capacity to individual units during outages, and measures the impact of equipment failures. It uses a first-child/next-sibling ForestTree, three custom binary search trees, and a custom binary min-heap.

## Repository

| Path | Contents |
|---|---|
| src/ | Menu, network simulation, entities, BST, and min-heap |
| data/sample/ | Official 23-unit sample dataset |
| data/practice/ | Official 151-unit practice dataset and expected results |
| data/sample_small_T01/ | Sample variant with reduced T01 capacity |
| tests/ | Seven standalone C++ regression tests and their plain-text fixtures |
| docs/DESIGN.md | Data structures, object lifetime, and complexity analysis |
| outputs/ | Five generated submission reports |
| Group_Antonio_George.zip | Submission archive containing src/ and outputs/ |

## Build and run

Use a C++ compiler with C++11 support or newer. Run these commands from the repository root. The application uses the C++ standard library headers allowed by the assignment and requires no third-party libraries.

**Windows PowerShell with MinGW-w64/MSYS2 GCC on PATH**

~~~powershell
g++ -std=c++11 -Wall -Wextra -Wpedantic -Wconversion -Wshadow src/main.cpp src/Network.cpp -o powergrid.exe
.\powergrid.exe
~~~

**Linux**

~~~sh
g++ -std=c++11 -Wall -Wextra -Wpedantic -Wconversion -Wshadow src/main.cpp src/Network.cpp -o powergrid
./powergrid
~~~

Choose **1** and enter **data/sample** or **data/practice**. Press Enter at the folder prompt to use the current working directory. A successful load starts a fresh simulation with all elements UP and prints the EDL, GEN, and DARK counts. Load again between official scenarios so earlier failures are cleared.

## Menu

| Option | Action |
|---|---|
| 1. Load data | Read the four input files, link the network, and compute its initial supply. |
| 2. Fail element | Mark the given plant, substation, transformer, or generator DOWN and recompute. |
| 3. Restore element | Mark the given element UP and recompute. A grid element still needs an energized parent to receive power. |
| 4. Status summary | Show and save unit totals, DOWN elements, overload warnings, and DARK units to status.txt. |
| 5. Print network | Save the grid, transformer assignments, buildings without EDL, and generator statistics to network.txt. |
| 6. Critical elements | Show and save the five worst individual failures to critical.txt, using the current failures as the starting state. |
| 0. Exit | Close the program. End-of-input also exits cleanly at any prompt. |

Reports are written in the current working directory. Options 2–6 require a loaded dataset. Element IDs at the menu are case-insensitive.

## Input files

Each file has one pipe-delimited record per line, without a column header. Capacities and demands are in amperes. The source list inside a building record uses commas.

| File | Fields in order | Example |
|---|---|---|
| grid.txt | ID, PARENT, CAPACITY, NAME | P01&#124;-&#124;1000&#124;Zouk Plant |
| generators.txt | ID, CAPACITY, NAME | G01&#124;150&#124;Abou Tony |
| buildings.txt | ID, NAME, T1,T2,T3 (one to three sources) | B01&#124;Haddad Bldg&#124;T01,T02 |
| units.txt | BUILDING, UNIT, EDL_AMPS, GEN, GEN_AMPS, PRIORITY | B01&#124;Clinic&#124;40&#124;G01&#124;30&#124;1 |

The EDL hierarchy is **Plant → Substation → Transformer**. An ID is P, S, T, B, or G followed by exactly two digits. The program compares IDs as strings. A plant has parent **-**. Put parents before their children in grid.txt. Siblings and records in the other files may appear out of ID order. A unit without a generator subscription uses **-** for GEN and **0** for GEN_AMPS. Unit names identify units within their own building. Priorities are **1** for critical units, **2** for shared services such as elevators and pumps, and **3** for households and shops.

## Supply computation

1. **Energize the grid.** An UP plant is energized. An UP substation or transformer is energized when its parent is energized. The network report displays **UP (not energized)** if an upstream failure cuts power to an otherwise UP element.
2. **Assign buildings.** A building's load is the sum of its units' EDL demands. In round 1, try every building's preferred transformer in ascending building ID order. In rounds 2 and 3, try the corresponding backup source for buildings still unassigned. An energized transformer accepts a whole building when the total fits its capacity, including an exact fit. Once all three rounds are complete, one ascending-ID pass forms the transformer report lists.
3. **Allocate generators.** For each UP generator, queue a request for every subscriber whose building has no EDL assignment. The min-heap serves lower numeric priority first. Equal priorities follow ascending building ID and then the unit's order in units.txt within that building. A request uses its full subscribed amount if it fits. A request that exceeds remaining capacity increments the refusal count, and the heap continues with later requests. A DOWN generator shows zero usage, served, and not-served counts.
4. **Set unit states.** Units in a building with a transformer assignment are **EDL**. Otherwise, a unit is **GEN** if its request was served and **DARK** if it has no supply. The status report lists DARK units by priority, then building ID, then file order.

Afterward, transformer loads roll up to substations and then plants. A substation or plant whose computed load exceeds capacity is reported as **OVERLOADED**. Transformer capacity constrains assignment. Upstream capacity is used for warnings.

For critical analysis, the program temporarily fails each currently UP grid element or generator, recomputes supply, and records the resulting total number of DARK units. It restores each tested element before testing another, then recomputes with the original failures. Results rank by descending DARK count and ascending ID on ties, with at most five rows printed.

## Tests and expected results

From the repository root, create a build directory with `mkdir build`. Compile and run each test separately. For example, on Linux:

~~~sh
g++ -std=c++11 -Wall -Wextra -Wpedantic -Wconversion -Wshadow tests/test_supply.cpp src/Network.cpp -o build/test_supply
./build/test_supply
~~~

On Windows PowerShell, use `-o build/test_supply.exe` and run `.\build\test_supply.exe`. Repeat with the matching source and executable name for each test.

| Test | Coverage |
|---|---|
| test_bst | Insertions, lookups, duplicate keys, and sorted traversal |
| test_entities | Entity initialization, tree links, and request tie-breaking |
| test_heap | Empty and single-element heaps, insertion, extraction, and clearing |
| test_load | Repeated loading, recovery, and each missing-file stage |
| test_network_h | Standalone header and empty network interface |
| test_reports | Complete sample reports, sample ranking, dispatch edge cases, large loads, and report restoration |
| test_supply | Eight official scenarios, practice statistics and ranking, and the small-T01 variant |

Each program prints the number of checks passed and returns a nonzero exit code on failure. On systems that provide sanitizer runtimes, add `-g -fsanitize=address,undefined,leak -fno-omit-frame-pointer` to the compile commands for the application and tests.

To check the interactive menu, start the application, enter a blank line, letters, a very large number, and an out-of-range number at the choice prompt, then load an invalid folder. Next load `data/sample`. Try both an unknown ID and a building ID, fail T01 twice, and restore T01 twice. Check for `Not found`, the already-DOWN or already-UP messages, and the summaries `9 / 11 / 3` and `23 / 0 / 0`. Try ending input at the menu and at the folder or ID prompt in separate runs.

| Dataset | Scenario | EDL | GEN | DARK |
|---|---|---:|---:|---:|
| Sample | No failure | 23 | 0 | 0 |
| Sample | T01 DOWN | 9 | 11 | 3 |
| Sample | S01 DOWN | 0 | 15 | 8 |
| Sample | T01 and G01 DOWN | 9 | 0 | 14 |
| Practice | No failure | 151 | 0 | 0 |
| Practice | P03 DOWN | 23 | 36 | 92 |
| Practice | S34 and G03 DOWN | 110 | 20 | 21 |
| Practice | T41, T72, and T74 DOWN | 124 | 4 | 23 |

The practice tests also check generator usage, capacity, served and not-served counts, overloads, and the no-failure critical ranking. The sample report tests check building assignments, loads, generator statistics, and each DARK unit. The synthetic fixtures exercise third choices, exact capacity, generator priority ties, oversized requests, overloads, and critical analysis with elements already DOWN. [Practice expected results](data/practice/expected.txt) · [System design](docs/DESIGN.md)

## Generate the submission reports

Run the compiled application from the repository root. Enter the menu selections below in order and move the files after each run. A saved report uses the current simulation state.

| Run | Menu input | Save to |
|---|---|---|
| Practice, no failure | 1 → data/practice → 5 → 4 → 6 → 0 | outputs/network.txt, outputs/status.txt, outputs/critical.txt |
| Sample B | 1 → data/sample → 2 → T01 → 4 → 0 | Move status.txt to outputs/status_sample_B.txt |
| Sample C | 1 → data/sample → 2 → S01 → 4 → 0 | Move status.txt to outputs/status_sample_C.txt |

Package the six source files under **src/** and the five reports under **outputs/** in **Group_Antonio_George.zip**. Keep datasets, tests, and project documentation in the repository, and keep build products in the ignored build directory.
