#include "PigeonPulse.hpp"

#include <vector>

TEST(passing, plain) { ASSERT_TRUE(true); }

/** setup() has to run for every test of the fixture, each test has its own object */
struct Numbers : PigeonPulse::Testable {
    std::vector<int> values;
    void setup() override { values.push_back(1); }
};

TEST_F(Numbers, first) {
    ASSERT_EQ(values.size(), 1);
    values.push_back(2);
}

TEST_F(Numbers, second) {
    ASSERT_EQ(values.size(), 1);
    ASSERT_EQ(getName(), "second");
}

TEST(passing, registered) {
    using PigeonPulse::TestController;
    ASSERT_EQ(TestController::getTestCollection("passing").getName(), "passing");
    ASSERT_EQ(TestController::getTestCollection("Numbers").failedCount(), 0);
}
