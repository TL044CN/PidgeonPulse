#include "Tern.hpp"

namespace {

struct Sample : Tern::Testable {
    Sample() : Testable("sample") {}
    void run() override { ASSERT_TRUE(false); }
} sample;

const bool registered = [] {
    Tern::TestController::addTestCollection("failing").addTest(&sample);
    return true;
}();

} // namespace
