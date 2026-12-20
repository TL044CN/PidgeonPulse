//! [main]
#include "PigeonPulse.hpp"

#include <cstdlib>
#include <iostream>

TEST(fast, truth) { ASSERT_TRUE(true); }

TEST(slow, skippedByThisProgram) { fail(); }

int main() {
    auto& collection = PigeonPulse::TestController::getTestCollection("fast");

    std::cout << collection.generateReport();

    return collection.failedCount() == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
//! [main]
