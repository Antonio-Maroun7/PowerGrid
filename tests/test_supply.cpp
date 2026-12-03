#include <iostream>
#include "../src/Network.h"

// Purpose : load a folder and print the 3 unit counts.
// Input   : folder.   Output: none.
void check(const std::string& folder) {
    Network net;
    if (!net.load(folder, std::cout)) return;
    std::cout << "EDL " << net.getEdl() << " | GEN " << net.getGen()
              << " | DARK " << net.getDark() << "\n";
}

int main() {
    check("data/sample");            // EDL 23 | GEN 0 | DARK 0
    check("data/sample_small_T01");  // EDL 9 | GEN 11 | DARK 3
    return 0;
}