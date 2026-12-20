#include "PigeonPulse.hpp"

#include <cmath>
#include <optional>
#include <ostream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

//! [conditions]
TEST(assertions, conditions) {
    const std::optional<int> value = 7;
    ASSERT_TRUE(value);
    ASSERT_FALSE(value == 8);
}
//! [conditions]

//! [values]
TEST(assertions, values) {
    const std::vector<int> numbers{1, 2, 3};
    ASSERT_EQ(numbers.size(), 3);
    ASSERT_EQ(numbers, (std::vector<int>{1, 2, 3}));
    ASSERT_EQ(std::string("coo"), "coo");
    ASSERT_NE(numbers.front(), numbers.back());
}
//! [values]

//! [floating]
TEST(assertions, floatingPoint) {
    const double sum = 0.1 + 0.2;
    ASSERT_TRUE(std::abs(sum - 0.3) < 1e-9);
}
//! [floating]

//! [printable]
struct Point {
    int x;
    int y;

    bool operator==(const Point&) const = default;
};

std::ostream& operator<<(std::ostream& stream, const Point& point) {
    return stream << "(" << point.x << ", " << point.y << ")";
}

TEST(assertions, ownTypes) { ASSERT_EQ((Point{1, 2}), (Point{1, 2})); }
//! [printable]

//! [exceptions]
void launch(int pigeons) {
    if (pigeons < 1) throw std::invalid_argument("no pigeons");
}

TEST(assertions, exceptions) {
    ASSERT_THROW(launch(0), std::invalid_argument);
    ASSERT_THROW(launch(0), std::logic_error);
    ASSERT_ANY_THROW(launch(0));
    ASSERT_NO_THROW(launch(1));
}
//! [exceptions]
