#include "PigeonPulse.hpp"
#include "TestController.hpp"

#ifdef PIGEON_PULSE_CONFIG_MAIN
#include <fstream>

using namespace PigeonPulse;

int main(int argc, char** argv) {

    std::ofstream logFile("test.report");

    TestController::runTests();
    logFile << TestController::generateReport();

    logFile.close();

    return EXIT_SUCCESS;
}

#endif
