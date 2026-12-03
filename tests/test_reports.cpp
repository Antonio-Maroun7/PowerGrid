#include <iostream>
#include "../src/Network.h"

int main() {
    Network net;
    net.load("data/sample", std::cout);

    std::cout << "--- critical elements (scenario A)\n";
    net.criticalAnalysis(std::cout);

    std::cout << "--- fail T01 (scenario B)\n";
    net.setStatus("T01", false);
    net.computeSupply();
    net.printSummaryLine(std::cout);
    net.writeStatus(std::cout);

    std::cout << "--- network\n";
    net.writeNetwork(std::cout);

    std::cout << "--- unknown ID: " << net.setStatus("X99", false) << "\n";   // -1
    return 0;
}