/*
 * Project: Power Grid & Generator Network in C++
 * Course: CSIS217 - Advanced Data Structures
 * Authors: Antonio Maroun, George Frangieh
 * Date: December 2026
 * File: Checks.h
 * Description: Expected-value comparisons and exit codes shared by the C++ tests.
 */
#ifndef TEST_CHECKS_H
#define TEST_CHECKS_H

#include <iostream>
#include <string>

class Checks {
    int count = 0;
    int failures = 0;

public:
    // Purpose: record a comparison and print the values on failure.
    // Input: label, the check description, and the actual and expected values.
    // Output: true if the values match.
    template <typename Actual, typename Expected>
    bool expect(const std::string& label, const Actual& actual, const Expected& expected) {
        ++count;
        if (actual == expected) return true;
        ++failures;
        std::cerr << "FAIL " << label << "\nExpected: " << expected
                  << "\nActual: " << actual << "\n";
        return false;
    }

    // Purpose: report how many comparisons passed.
    // Input: None.
    // Output: process exit code, 0 for success and 1 for failure.
    int finish() const {
        std::cout << count - failures << "/" << count << " checks passed\n";
        return failures == 0 ? 0 : 1;
    }
};

#endif
