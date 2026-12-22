#include "Tern.hpp"

#include <stdexcept>
#include <string>
#include <vector>

TEST(strings, parsesNumbers) {
    ASSERT_EQ(std::stoi("42"), 42);
    ASSERT_THROW(std::stoi("tern"), std::invalid_argument);
}

struct Flock : Tern::Testable {
    std::vector<std::string> terns;

    void setup() override { terns = {"Ada", "Grace"}; }
};

TEST_F(Flock, hasTwoTerns) { ASSERT_EQ(terns.size(), 2); }

TEST_F(Flock, canGrow) {
    terns.push_back("Alan");
    ASSERT_EQ(terns.back(), "Alan");
}
