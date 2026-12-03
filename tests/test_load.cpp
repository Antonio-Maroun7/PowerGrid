/*
 * Project: Power Grid & Generator Network in C++
 * Course: CSIS217 - Advanced Data Structures
 * Authors: Antonio Maroun, George Frangieh
 * Date: December 2026
 * File: test_load.cpp
 * Description: Exercises repeated loads and every partial-load cleanup path.
 */
#include "Checks.h"
#include "../src/Network.h"
#include <sstream>

// Purpose: verify cleanup and recovery with complete and incomplete datasets.
// Input: None.
// Output: 0 if every check passes, 1 otherwise.
int main() {
    Checks checks;
    const std::string fixtureRoot = "tests/fixtures/load";
    const std::string missing[] = {"grid.txt", "generators.txt", "buildings.txt", "units.txt"};
    const std::string emptyStatus =
        "EDL: 0 | GEN: 0 | DARK: 0 | TOTAL: 0\nDOWN: none\nOVERLOADED: none\nDARK UNITS: none\n";

    Network net;
    std::ostringstream messages;
    for (int cycle = 0; cycle < 3; ++cycle) {
        checks.expect("load practice", net.load("data/practice/", messages), true);
        checks.expect("practice EDL count", net.getEdl(), 151);
        checks.expect("fail practice transformer", net.setStatus("T41", false), 1);
        checks.expect("replace practice with sample", net.load("data/sample", messages), true);
        checks.expect("previous grid IDs cleared", net.setStatus("T41", true), -1);
        checks.expect("sample EDL count", net.getEdl(), 23);

        for (const std::string& file : missing) {
            const std::string folder = fixtureRoot + "/missing-" + file;
            messages.str("");
            checks.expect("load without " + file, net.load(folder, messages), false);
            checks.expect("load error for " + file, messages.str(), "Cannot open " + folder + "/" + file + "\n");
            checks.expect("unloaded after missing " + file, net.isLoaded(), false);
            checks.expect("grid index empty after missing " + file, net.setStatus("T01", false), -1);
            checks.expect("generator index empty after missing " + file, net.setStatus("G01", false), -1);
            std::ostringstream status, network;
            net.writeStatus(status);
            net.writeNetwork(network);
            checks.expect("cleared status after missing " + file, status.str(), emptyStatus);
            checks.expect("cleared network after missing " + file, network.str(),
                          "BUILDINGS ON GENERATORS: none\nGENERATORS:\n");
            checks.expect("recover after missing " + file, net.load("data/sample", messages), true);
            checks.expect("recovered sample EDL count", net.getEdl(), 23);
        }
    }
    net.clear();
    net.clear();
    checks.expect("clear is repeatable", net.isLoaded(), false);
    checks.expect("load without units before destruction",
                  net.load(fixtureRoot + "/missing-units.txt", messages), false);
    return checks.finish();
}
