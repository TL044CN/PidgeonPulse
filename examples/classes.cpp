#include "PigeonPulse.hpp"

//! [class]
namespace {

struct Addition : PigeonPulse::Testable {
    Addition() : Testable("addition") {}

    void run() override { ASSERT_EQ(1 + 1, 2); }
} addition;

const bool registered = [] {
    PigeonPulse::TestController::addTestCollection("math").addTest(&addition);
    return true;
}();

} // namespace
//! [class]
