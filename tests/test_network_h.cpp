/*
 * Project: Power Grid & Generator Network in C++
 * Course: CSIS217 - Advanced Data Structures
 * Authors: Antonio Maroun, George Frangieh
 * Date: December 2026
 * File: test_network_h.cpp
 * Description: Compiles Network.h as the first include and checks the empty public interface.
 */
#include "../src/Network.h"
#include "Checks.h"
#include <sstream>

// Purpose: verify queries and recomputation on a freshly constructed network.
// Input: None.
// Output: 0 if every check passes, 1 otherwise.
int main() {
    Checks checks;
    Network net;
    net.computeSupply();
    checks.expect("fresh network is unloaded", net.isLoaded(), false);
    checks.expect("empty EDL count", net.getEdl(), 0);
    checks.expect("empty GEN count", net.getGen(), 0);
    checks.expect("empty DARK count", net.getDark(), 0);
    std::ostringstream summary;
    net.printSummaryLine(summary);
    checks.expect("empty summary", summary.str(), "EDL: 0 units | GEN: 0 units | DARK: 0 units\n");
    return checks.finish();
}
