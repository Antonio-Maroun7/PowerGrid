/*
 * Project: Power Grid & Generator Network in C++
 * Course: CSIS217 - Advanced Data Structures
 * Authors: Antonio Maroun, George Frangieh
 * Date: December 2026
 * File: test_supply.cpp
 * Description: Checks all official sample and practice scenarios against expected results.
 */
#include "Checks.h"
#include "../src/Network.h"
#include <fstream>
#include <sstream>

struct Scenario {
    const char* name;
    const char* failures[3];
    int edl, gen, dark;
};

// Purpose: read one official expected-result line with either LF or CRLF endings.
// Input: input, the fixture stream, and line, the string to fill.
// Output: true if a line was read.
static bool readExpectedLine(std::istream& input, std::string& line) {
    if (!std::getline(input, line)) return false;
    if (!line.empty() && line.back() == '\r') line.pop_back();
    return true;
}

// Purpose: compare practice report fields with the supplied expected.txt block.
// Input: checks, the comparison recorder, net, the computed network, and title, the block heading.
// Output: None.
static void checkPracticeReports(Checks& checks, Network& net, const std::string& title) {
    std::ifstream expected("data/practice/expected.txt");
    std::string line;
    while (readExpectedLine(expected, line) && line != title) {}
    if (!checks.expect("official practice block", line, title)) return;

    std::ostringstream status, network;
    net.writeStatus(status);
    net.writeNetwork(network);
    std::istringstream statusLines(status.str()), generatorLines(network.str());
    std::string actual, expectedStatus, expectedOverload;
    readExpectedLine(expected, expectedStatus);
    readExpectedLine(expected, expectedOverload);
    std::getline(statusLines, actual);
    checks.expect(title + " status counts", "  " + actual, expectedStatus);
    std::getline(statusLines, actual);  // DOWN line
    std::getline(statusLines, actual);
    checks.expect(title + " overload warnings", "  " + actual, expectedOverload);

    while (std::getline(generatorLines, actual) && actual != "GENERATORS:") {}
    for (int i = 0; i < 4; ++i) {
        std::string expectedGenerator;
        if (!checks.expect(title + " official generator line available",
                           readExpectedLine(expected, expectedGenerator), true)) return;
        if (!checks.expect(title + " generator line present",
                           static_cast<bool>(std::getline(generatorLines, actual)), true)) return;
        const auto gap = actual.find(" | ");
        const auto idEnd = actual.find(' ');
        if (!checks.expect(title + " generator line format", gap != std::string::npos, true)) return;
        checks.expect(title + " generator data", "  " + actual.substr(0, idEnd) + actual.substr(gap),
                      expectedGenerator);
    }
    checks.expect(title + " no extra generators", static_cast<bool>(std::getline(generatorLines, actual)), false);

    if (title == "1. No failure") {
        while (readExpectedLine(expected, line) && line != "Critical elements (option 6, from situation 1):") {}
        std::string ranking;
        while (readExpectedLine(expected, line)) {
            if (line.size() > 2) ranking += line.substr(2) + "\n";
        }
        std::ostringstream critical, networkAfter, statusAfter;
        net.criticalAnalysis(critical);
        checks.expect("official practice top five", critical.str(), ranking);
        net.writeNetwork(networkAfter);
        net.writeStatus(statusAfter);
        checks.expect("practice network restored after critical analysis", networkAfter.str(), network.str());
        checks.expect("practice status restored after critical analysis", statusAfter.str(), status.str());
    }
}

// Purpose: load a fresh dataset, apply a scenario, and check its supply and reports.
// Input: checks, folder, scenario, and whether to compare the practice report fields.
// Output: None.
static void checkScenario(Checks& checks, const std::string& folder, const Scenario& scenario,
                          bool practice) {
    Network net;
    std::ostringstream messages;
    const std::string label = folder + " / " + scenario.name;
    if (!checks.expect(label + " load", net.load(folder, messages), true)) return;
    checks.expect(label + " loaded inventory", messages.str(), practice
        ? "Loaded 2 plants, 4 substations, 13 transformers, 26 buildings, 151 units, 4 generators.\n"
        : "Loaded 1 plants, 1 substations, 2 transformers, 4 buildings, 23 units, 2 generators.\n");
    for (const char* id : scenario.failures) {
        if (id != nullptr) checks.expect(label + " fail " + id, net.setStatus(id, false), 1);
    }
    net.computeSupply();
    const std::string actual = std::to_string(net.getEdl()) + "/" + std::to_string(net.getGen())
                             + "/" + std::to_string(net.getDark());
    const std::string expected = std::to_string(scenario.edl) + "/" + std::to_string(scenario.gen)
                               + "/" + std::to_string(scenario.dark);
    std::cout << label << " EDL/GEN/DARK expected " << expected << ", actual " << actual << "\n";
    checks.expect(label + " EDL/GEN/DARK", actual, expected);
    if (practice) checkPracticeReports(checks, net, scenario.name);
}

// Purpose: run the eight official supply scenarios and the small-T01 variant.
// Input: None.
// Output: 0 if every check passes, 1 otherwise.
int main() {
    Checks checks;
    const Scenario sample[] = {
        {"No failure", {}, 23, 0, 0},
        {"Fail T01", {"T01"}, 9, 11, 3},
        {"Fail S01", {"S01"}, 0, 15, 8},
        {"Fail T01 and G01", {"T01", "G01"}, 9, 0, 14}
    };
    const Scenario practice[] = {
        {"1. No failure", {}, 151, 0, 0},
        {"2. Fail P03", {"P03"}, 23, 36, 92},
        {"3. Fail S34 and G03", {"S34", "G03"}, 110, 20, 21},
        {"4. Fail T41 and T72 and T74", {"T41", "T72", "T74"}, 124, 4, 23}
    };
    for (const Scenario& scenario : sample) checkScenario(checks, "data/sample", scenario, false);
    for (const Scenario& scenario : practice) checkScenario(checks, "data/practice", scenario, true);
    checkScenario(checks, "data/sample_small_T01", Scenario{"No failure", {}, 9, 11, 3}, false);
    return checks.finish();
}
