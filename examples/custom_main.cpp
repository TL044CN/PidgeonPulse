//! [main]
#include "Tern.hpp"

#include <cstdlib>
#include <iostream>

TEST(fast, truth) { ASSERT_TRUE(true); }

TEST(slow, skippedByThisProgram) { fail(); }

int main() {
    auto& collection = Tern::TestController::getTestCollection("fast");

    std::cout << collection.generateReport();

    return collection.failedCount() == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
//! [main]
