#include "PigeonPulse.hpp"

#include <stdexcept>
#include <string>
#include <vector>

TEST(strings, parsesNumbers) {
    ASSERT_EQ(std::stoi("42"), 42);
    ASSERT_THROW(std::stoi("pigeon"), std::invalid_argument);
}

struct Flock : PigeonPulse::Testable {
    std::vector<std::string> pigeons;

    void setup() override { pigeons = {"Ada", "Grace"}; }
};

TEST_F(Flock, hasTwoPigeons) { ASSERT_EQ(pigeons.size(), 2); }

TEST_F(Flock, canGrow) {
    pigeons.push_back("Alan");
    ASSERT_EQ(pigeons.back(), "Alan");
}
