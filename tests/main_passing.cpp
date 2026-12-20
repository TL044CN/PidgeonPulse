#include "PigeonPulse.hpp"

namespace {

struct Sample : PigeonPulse::Testable {
    Sample() : Testable("sample") {}
    void run() override { ASSERT_TRUE(true); }
} sample;

const bool registered = [] {
    PigeonPulse::TestController::addTestCollection("passing").addTest(&sample);
    return true;
}();

} // namespace
