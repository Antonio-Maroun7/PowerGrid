/*
 * Project : Power Grid & Generator Network in C++ (CSIS217 - Advanced Data Structures)
 * Authors : Antonio Maroun, George Frangieh
 * Date    : December 2026
 * File    : main.cpp
 *
 * The menu loop. Every input is read as a whole line with getline, so a wrong
 * input (letters, empty line, end of input) can never crash the program.
 */
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include "Network.h"

// Purpose : remove spaces / tabs / '\r' at both ends of a string.
// Input   : s.   Output: trimmed copy.
static std::string trim(const std::string& s) {
    size_t a = 0, b = s.size();
    while (a < b && (s[a] == ' ' || s[a] == '\t')) a++;
    while (b > a && (s[b - 1] == ' ' || s[b - 1] == '\t' || s[b - 1] == '\r')) b--;
    return s.substr(a, b - a);
}

// Purpose : convert a string to upper case (so "t01" is accepted as "T01").
// Input   : s.   Output: upper-case copy.
static std::string toUpper(std::string s) {
    for (size_t i = 0; i < s.size(); i++)
        if (s[i] >= 'a' && s[i] <= 'z') s[i] = (char)(s[i] - 'a' + 'A');
    return s;
}

// Purpose : show a prompt and read one line.
// Input   : prompt, line = where the answer goes.
// Output  : false if the input has ended (Ctrl+D / Ctrl+Z), true otherwise.
static bool readLine(const std::string& prompt, std::string& line) {
    std::cout << prompt;
    if (!std::getline(std::cin, line)) return false;
    line = trim(line);
    return true;
}

// Purpose : print the menu.   Input: none.   Output: none.
static void showMenu() {
    std::cout << "\n===== Power Grid & Generator Network =====\n"
              << "1. Load data\n"
              << "2. Fail element\n"
              << "3. Restore element\n"
              << "4. Status summary\n"
              << "5. Print network\n"
              << "6. Critical elements\n"
              << "0. Exit\n";
}

// Purpose : options 2 and 3 - ask for an ID, change its status, recompute, print summary.
// Input   : net, up = true to restore, false to fail.
// Output  : false if the input has ended.
static bool changeStatus(Network& net, bool up) {
    std::string id;
    if (!readLine("Enter element ID: ", id)) return false;
    int result = net.setStatus(toUpper(id), up);
    if (result < 0) {
        std::cout << "Not found\n";
        return true;
    }
    if (result == 0) std::cout << toUpper(id) << " is already " << (up ? "UP" : "DOWN") << ".\n";
    else             std::cout << toUpper(id) << " is now " << (up ? "UP" : "DOWN") << ".\n";
    net.computeSupply();
    net.printSummaryLine(std::cout);
    return true;
}

// Purpose : program entry point - the menu loop.
// Input   : none.   Output: 0.
int main() {
    Network net;
    std::string choice;

    while (true) {
        showMenu();
        if (!readLine("Choice: ", choice)) break;

        if (choice == "0") {
            break;
        } else if (choice == "1") {
            std::string folder;
            if (!readLine("Data folder (press Enter for the current folder): ", folder)) break;
            if (net.load(folder, std::cout)) net.printSummaryLine(std::cout);
        } else if (choice == "2" || choice == "3" || choice == "4" || choice == "5" || choice == "6") {
            if (!net.isLoaded()) {
                std::cout << "Please load the data first (option 1).\n";
                continue;
            }
            if (choice == "2") {
                if (!changeStatus(net, false)) break;
            } else if (choice == "3") {
                if (!changeStatus(net, true)) break;
            } else if (choice == "4") {
                net.writeStatus(std::cout);
                std::ofstream file("status.txt");
                if (file) { net.writeStatus(file); std::cout << "(written to status.txt)\n"; }
                else std::cout << "Cannot write status.txt\n";
            } else if (choice == "5") {
                std::ofstream file("network.txt");
                if (file) { net.writeNetwork(file); std::cout << "Network written to network.txt\n"; }
                else std::cout << "Cannot write network.txt\n";
            } else {
                std::ostringstream report;          // run the analysis once,
                net.criticalAnalysis(report);       // then show it and save it
                std::cout << report.str();
                std::ofstream file("critical.txt");
                if (file) { file << report.str(); std::cout << "(written to critical.txt)\n"; }
                else std::cout << "Cannot write critical.txt\n";
            }
        } else {
            std::cout << "Invalid choice, please type a number from 0 to 6.\n";
        }
    }
    std::cout << "Goodbye.\n";
    return 0;
}