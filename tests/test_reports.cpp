/*
 * Project: Power Grid & Generator Network in C++
 * Course: CSIS217 - Advanced Data Structures
 * Authors: Antonio Maroun, George Frangieh
 * Date: December 2026
 * File: test_reports.cpp
 * Description: Checks exact report text and restoration with a small synthetic network.
 */
#include "Checks.h"
#include "../src/Network.h"
#include <sstream>

// Purpose: check a critical ranking and verify that both reports are restored exactly.
// Input: checks, net, and the expected ranking in report format.
// Output: None.
static void checkCritical(Checks& checks, Network& net, const std::string& expected) {
    std::ostringstream networkBefore, statusBefore, critical, networkAfter, statusAfter;
    net.writeNetwork(networkBefore);
    net.writeStatus(statusBefore);
    net.criticalAnalysis(critical);
    net.writeNetwork(networkAfter);
    net.writeStatus(statusAfter);
    checks.expect("critical ranking", critical.str(), expected);
    checks.expect("network restored after critical analysis", networkAfter.str(), networkBefore.str());
    checks.expect("status restored after critical analysis", statusAfter.str(), statusBefore.str());
}

// Purpose: verify all sample report details and the official baseline ranking.
// Input: checks, the comparison recorder.
// Output: None.
static void checkSampleReports(Checks& checks) {
    const std::string b01 = "B01 Haddad Bldg | 120 A\n";
    const std::string b02 = "B02 Khoury Bldg | 100 A\n";
    const std::string b03 = "B03 Saliba Bldg | 150 A\n";
    const std::string b04 = "B04 Nassar Bldg | 80 A\n";
    const std::string t02 =
        "        T02 Sassine 2 | UP | load 230/250\n"
        "            " + b03 + "            " + b04;
    const std::string partialGrid =
        "P01 Zouk Plant | UP | load 230/1000\n"
        "    S01 Achrafieh Sub | UP | load 230/600\n"
        "        T01 Sassine 1 | DOWN | load 0/300\n" + t02;
    const std::string backup =
        "BUILDINGS ON GENERATORS:\n    " + b01 + "    " + b02;
    const std::string g01Serving = "G01 Abou Tony | UP | used 145/150 | served 11 | not served 3\n";
    const std::string g02Idle = "G02 Hajj Sami | UP | used 0/100 | served 0 | not served 0\n";
    const std::string darkB02 = "    B02 Apt4 3\n    B02 Apt5 3\n    B02 Apt6 3\n";
    const struct {
        const char* name;
        const char* failures[2];
        std::string network;
        std::string status;
    } cases[] = {
        {"A", {},
            "P01 Zouk Plant | UP | load 450/1000\n"
            "    S01 Achrafieh Sub | UP | load 450/600\n"
            "        T01 Sassine 1 | UP | load 220/300\n"
            "            " + b01 + "            " + b02 + t02 +
            "BUILDINGS ON GENERATORS: none\nGENERATORS:\n"
            "G01 Abou Tony | UP | used 0/150 | served 0 | not served 0\n" + g02Idle,
            "EDL: 23 | GEN: 0 | DARK: 0 | TOTAL: 23\nDOWN: none\nOVERLOADED: none\nDARK UNITS: none\n"},
        {"B", {"T01"},
            partialGrid + backup + "GENERATORS:\n" + g01Serving + g02Idle,
            "EDL: 9 | GEN: 11 | DARK: 3 | TOTAL: 23\nDOWN: T01\nOVERLOADED: none\nDARK UNITS:\n" + darkB02},
        {"C", {"S01"},
            "P01 Zouk Plant | UP | load 0/1000\n"
            "    S01 Achrafieh Sub | DOWN | load 0/600\n"
            "        T01 Sassine 1 | UP (not energized) | load 0/300\n"
            "        T02 Sassine 2 | UP (not energized) | load 0/250\n" +
            backup + "    " + b03 + "    " + b04 + "GENERATORS:\n" + g01Serving +
            "G02 Hajj Sami | UP | used 40/100 | served 4 | not served 0\n",
            "EDL: 0 | GEN: 15 | DARK: 8 | TOTAL: 23\nDOWN: S01\nOVERLOADED: none\nDARK UNITS:\n" + darkB02 +
            "    B03 Apt1 3\n    B03 Apt2 3\n    B03 Apt3 3\n    B03 Apt4 3\n    B03 Apt5 3\n"},
        {"D", {"T01", "G01"},
            partialGrid + backup + "GENERATORS:\n"
            "G01 Abou Tony | DOWN | used 0/150 | served 0 | not served 0\n" + g02Idle,
            "EDL: 9 | GEN: 0 | DARK: 14 | TOTAL: 23\nDOWN: T01, G01\nOVERLOADED: none\nDARK UNITS:\n"
            "    B01 Clinic 1\n    B01 Elevator 2\n    B02 Pump 2\n"
            "    B01 Apt1 3\n    B01 Apt2 3\n    B01 Apt3 3\n    B01 Apt4 3\n    B01 Apt5 3\n"
            "    B02 Apt1 3\n    B02 Apt2 3\n    B02 Apt3 3\n" + darkB02}
    };
    for (const auto& scenario : cases) {
        Network net;
        std::ostringstream messages, network, status;
        const std::string label = std::string("Sample ") + scenario.name;
        if (!checks.expect(label + " fresh load", net.load("data/sample", messages), true)) continue;
        for (const char* id : scenario.failures) {
            if (id != nullptr) checks.expect(label + " fail " + id, net.setStatus(id, false), 1);
        }
        net.computeSupply();
        net.writeNetwork(network);
        net.writeStatus(status);
        checks.expect(label + " complete network", network.str(), scenario.network);
        checks.expect(label + " complete status and DARK list", status.str(), scenario.status);
        if (scenario.failures[0] == nullptr) {
            checkCritical(checks, net,
                "1. P01 Zouk Plant: 8 DARK units\n"
                "2. S01 Achrafieh Sub: 8 DARK units\n"
                "3. T02 Sassine 2: 5 DARK units\n"
                "4. T01 Sassine 1: 3 DARK units\n"
                "5. G01 Abou Tony: 0 DARK units\n");
        }
    }
}

// Purpose: verify assignment and load roll-up above the 32-bit integer range.
// Input: checks, the comparison recorder.
// Output: None.
static void checkLargeLoads(Checks& checks) {
    Network net;
    std::ostringstream messages, network, status;
    if (!checks.expect("load large-amperage fixture", net.load("tests/fixtures/large_load", messages), true)) return;
    net.writeNetwork(network);
    net.writeStatus(status);
    checks.expect("large-amperage network and generator capacity", network.str(),
        "P01 Plant | UP | load 2500000000/2147483647 | OVERLOADED\n"
        "    S01 Substation | UP | load 2500000000/2147483647 | OVERLOADED\n"
        "        T01 Preferred Transformer | UP | load 1500000000/2147483647\n"
        "            B01 First Building | 1500000000 A\n"
        "        T02 Backup Transformer | UP | load 1000000000/2147483647\n"
        "            B02 Second Building | 1000000000 A\n"
        "BUILDINGS ON GENERATORS:\n"
        "    B03 Large Building | 3000000000 A\n"
        "GENERATORS:\n"
        "G01 Generator | UP | used 2147483647/2147483647 | served 2 | not served 0\n"
        "G02 Spare Generator | UP | used 0/3000000000 | served 0 | not served 0\n");
    checks.expect("large-amperage loads warn only", status.str(),
        "EDL: 2 | GEN: 2 | DARK: 0 | TOTAL: 4\nDOWN: none\nOVERLOADED: P01, S01\nDARK UNITS: none\n");
}

// Purpose: verify fallback order, capacity boundaries, heap scheduling, and report formats.
// Input: None.
// Output: 0 if every check passes, 1 otherwise.
int main() {
    Checks checks;
    Network net;
    std::ostringstream messages;
    if (!checks.expect("load report fixture", net.load("tests/fixtures/dispatch", messages), true)) {
        return checks.finish();
    }

    std::ostringstream network, status;
    net.writeNetwork(network);
    net.writeStatus(status);
    const std::string baselineNetwork = network.str();
    const std::string baselineStatus = status.str();
    checks.expect("pre-order, indentation, roll-up, exact capacity, and assignment order", network.str(),
        "P10 Main Plant | UP | load 22/12 | OVERLOADED\n"
        "    S10 West Sub | UP | load 7/6 | OVERLOADED\n"
        "        T10 West 1 | UP | load 2/4\n"
        "            B05 First Subscriber | 1 A\n"
        "            B06 Second Subscriber | 1 A\n"
        "        T11 West 2 | UP | load 5/8\n"
        "            B02 Backup | 5 A\n"
        "    S20 East Sub | UP | load 15/30\n"
        "        T20 East 1 | UP | load 5/5\n"
        "            B03 Preferred | 5 A\n"
        "        T30 East 2 | UP | load 10/10\n"
        "            B01 Third Choice | 6 A\n"
        "            B08 East Resident | 4 A\n"
        "P20 Spare Plant | UP | load 0/100\n"
        "    S30 Spare Sub | UP | load 0/100\n"
        "        T40 Spare Transformer | UP | load 0/4\n"
        "BUILDINGS ON GENERATORS:\n"
        "    B04 Off Grid | 10 A\n"
        "GENERATORS:\n"
        "G01 Small Generator | UP | used 0/3 | served 0 | not served 0\n"
        "G02 Main Generator | UP | used 5/5 | served 2 | not served 2\n");
    checks.expect("oversized request skipped, file-order ties, priority-sorted DARK units", status.str(),
        "EDL: 6 | GEN: 2 | DARK: 3 | TOTAL: 11\n"
        "DOWN: none\n"
        "OVERLOADED: P10, S10\n"
        "DARK UNITS:\n"
        "    B04 TooBig 1\n"
        "    B04 NoGen 1\n"
        "    B04 ASecond 2\n");
    checkCritical(checks, net,
        "1. P10 Main Plant: 8 DARK units\n"
        "2. S20 East Sub: 6 DARK units\n"
        "3. G02 Main Generator: 5 DARK units\n"
        "4. S10 West Sub: 5 DARK units\n"
        "5. T30 East 2: 5 DARK units\n");

    checks.expect("fail substation", net.setStatus("S10", false), 1);
    checks.expect("fail generator", net.setStatus("G02", false), 1);
    net.computeSupply();
    network.str("");
    status.str("");
    net.writeNetwork(network);
    net.writeStatus(status);
    const std::string failedNetwork = network.str();
    checks.expect("DOWN substation and UP descendants without power", failedNetwork.find(
        "    S10 West Sub | DOWN | load 0/6\n"
        "        T10 West 1 | UP (not energized) | load 0/4\n"
        "        T11 West 2 | UP (not energized) | load 0/8\n") != std::string::npos, true);
    checks.expect("generator statistics after failures", failedNetwork.find(
        "G01 Small Generator | UP | used 3/3 | served 1 | not served 1\n"
        "G02 Main Generator | DOWN | used 0/5 | served 0 | not served 0\n") != std::string::npos, true);
    checks.expect("building-ID request ties and DARK priority order after failures", status.str(),
        "EDL: 3 | GEN: 1 | DARK: 7 | TOTAL: 11\n"
        "DOWN: S10, G02\n"
        "OVERLOADED: P10\n"
        "DARK UNITS:\n"
        "    B04 TooBig 1\n"
        "    B04 NoGen 1\n"
        "    B04 ZFirst 2\n"
        "    B04 ASecond 2\n"
        "    B06 House 2\n"
        "    B02 House 3\n"
        "    B04 Small 3\n");
    checkCritical(checks, net,
        "1. P10 Main Plant: 10 DARK units\n"
        "2. S20 East Sub: 10 DARK units\n"
        "3. T30 East 2: 9 DARK units\n"
        "4. G01 Small Generator: 8 DARK units\n"
        "5. T20 East 1: 8 DARK units\n");

    checks.expect("restore substation", net.setStatus("S10", true), 1);
    checks.expect("restore generator", net.setStatus("G02", true), 1);
    net.computeSupply();
    network.str("");
    status.str("");
    net.writeNetwork(network);
    net.writeStatus(status);
    checks.expect("network after explicit restoration", network.str(), baselineNetwork);
    checks.expect("status after explicit restoration", status.str(), baselineStatus);

    const char* elements[] = {"P10", "P20", "S10", "S20", "S30", "T10", "T11", "T20", "T30", "T40", "G01", "G02"};
    for (const char* id : elements) checks.expect(std::string("fail ") + id, net.setStatus(id, false), 1);
    net.computeSupply();
    checkCritical(checks, net, "No element is UP.\n");
    checks.expect("restore just G01", net.setStatus("G01", true), 1);
    net.computeSupply();
    checkCritical(checks, net, "1. G01 Small Generator: 11 DARK units\n");

    checkSampleReports(checks);
    checkLargeLoads(checks);
    return checks.finish();
}
