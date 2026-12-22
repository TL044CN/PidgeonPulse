#include "Tern.hpp"

TEST(shared, passes) { ASSERT_TRUE(true); }
TEST(shared, fails) { ASSERT_EQ(1, 2); }
