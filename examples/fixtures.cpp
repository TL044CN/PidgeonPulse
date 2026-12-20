#include "PigeonPulse.hpp"

#include <vector>

//! [fixture]
struct Stack : PigeonPulse::Testable {
    std::vector<int> values;

    void setup() override { values = {1, 2, 3}; }
    void teardown() override { values.clear(); }

    void assertTop(int expected) {
        ASSERT_FALSE(values.empty());
        ASSERT_EQ(values.back(), expected);
    }
};

TEST_F(Stack, push) {
    values.push_back(4);
    assertTop(4);
}

TEST_F(Stack, pop) {
    values.pop_back();
    assertTop(2);
}
//! [fixture]
