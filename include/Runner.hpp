/**
 * @file Runner.hpp
 * @author TL044CN
 * @brief Run the tests as the command line says
 * @version 0.1
 * @date 2026-12-20
 *
 * @copyright Copyright (c) 2026
 *
 */
#pragma once

#include <iostream>

namespace PigeonPulse {

/**
 * @brief Run the registered tests as the command line arguments say. PigeonPulse::Main calls this.
 *
 * @param argc number of arguments, as given to main()
 * @param argv the arguments, as given to main(). The first one is the program name.
 * @param out where the report and the help text go
 * @param err where error messages go
 * @return int 0 if no test failed, 1 if a test failed, 2 if the arguments are wrong, no test matches the
 *         filter or the JUnit file cannot be written
 */
int runMain(int argc, const char* const* argv, std::ostream& out = std::cout, std::ostream& err = std::cerr);

} // namespace PigeonPulse
