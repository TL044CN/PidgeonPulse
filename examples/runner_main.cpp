//! [main]
#include "Tern.hpp"

#include <iostream>

TEST(service, starts) { ASSERT_TRUE(true); }

int main(int argc, char** argv) {
    std::clog << "Prepare what all tests need here\n";

    return Tern::runMain(argc, argv);
}
//! [main]
