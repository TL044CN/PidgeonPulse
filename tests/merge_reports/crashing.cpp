#include "Tern.hpp"

#include <cstdlib>

/** Ends the program in the middle of the run, without writing the report */
TEST(crash, exits) { std::_Exit(3); }
