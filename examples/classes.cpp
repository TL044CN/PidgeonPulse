#include "Tern.hpp"

//! [class]
namespace {

struct Addition : Tern::Testable {
    Addition() : Testable("addition") {}

    void run() override { ASSERT_EQ(1 + 1, 2); }
} addition;

const bool registered = [] {
    Tern::TestController::addTestCollection("math").addTest(&addition);
    return true;
}();

} // namespace
//! [class]
