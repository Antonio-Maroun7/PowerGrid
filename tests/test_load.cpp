#include <iostream>
#include "../src/Network.h"

int main() {
    Network net;
    net.load("data/sample", std::cout);    // Loaded 1 plants, 1 substations, ...
    net.load("wrong/folder", std::cout);   // Cannot open wrong/folder/grid.txt
    return 0;
}