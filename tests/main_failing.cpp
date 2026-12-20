#include "PigeonPulse.hpp"

namespace {

struct Sample : PigeonPulse::Testable {
    Sample() : Testable("sample") {}
    void run() override { ASSERT_TRUE(false); }
} sample;

const bool registered = [] {
    PigeonPulse::TestController::addTestCollection("failing").addTest(&sample);
    return true;
}();

} // namespace
