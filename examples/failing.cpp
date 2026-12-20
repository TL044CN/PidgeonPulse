#include "PigeonPulse.hpp"

#include <stdexcept>
#include <vector>

TEST(report, wrongValue) {
    const std::vector<int> pigeons{1, 2};
    ASSERT_EQ(pigeons.size(), 3);
}

TEST(report, severalFailures) {
    fail();
    fail(false, std::source_location::current(), "the loft is empty");
}

TEST(report, unexpectedException) { throw std::runtime_error("the hawk arrived"); }

TEST(report, passes) { ASSERT_TRUE(true); }
