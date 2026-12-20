#include "PigeonPulse.hpp"

#include <cstdlib>
#include <iostream>

int main() {
    using PigeonPulse::TestController;

    TestController::runTests();
    std::cout << TestController::generateReport();

    return TestController::failedCount() == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
