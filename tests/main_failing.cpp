#include "PigeonPulse.hpp"

namespace {

struct Sample : PigeonPulse::Testable {
    Sample() : Testable("sample") {}
    void run() override { assert_true(false); }
} sample;

const bool registered = [] {
    PigeonPulse::TestController::addTestCollection("failing").addTest(&sample);
    return true;
}();

} // namespace
