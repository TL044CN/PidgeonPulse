#include "Testable.hpp"

#include <stdexcept>
#include <utility>

namespace PigeonPulse {

Testable::Testable(std::string name) : mTestName(std::move(name)) {}

void Testable::setup() {}
void Testable::teardown() {}

std::string Testable::describe(std::string_view expression, const std::string& details) {
    if (expression.empty()) return details;
    return std::string(expression) + "\n" + details;
}

void Testable::fail(bool fatal, std::source_location location, std::string message) {
    mFailed = true;
    mFailInfos.push_back({location, nullptr, std::move(message)});
    if (fatal) {
        throw AbortTest{};
    }
}

void Testable::failWithException(std::exception_ptr exception, bool fatal, std::source_location location,
                                 std::string message) {
    mFailed = true;
    mThrewException = true;
    mFailInfos.push_back({location, std::move(exception), std::move(message)});
    if (fatal) {
        throw AbortTest{};
    }
}

void Testable::assertTrue(bool condition, std::source_location location, std::string_view expression) {
    if (!condition) {
        fail(true, location, describe(expression, "the condition is false"));
    }
}

void Testable::assertFalse(bool condition, std::source_location location, std::string_view expression) {
    if (condition) {
        fail(true, location, describe(expression, "the condition is true"));
    }
}

std::chrono::duration<double> Testable::getDuration() const {
    if (!mResultReady) {
        throw std::runtime_error("Test has not been run yet.");
    }
    return mEndTime - mStartTime;
}

bool Testable::resultReady() const { return mResultReady; }

bool Testable::getResult() const {
    if (!mResultReady) {
        throw std::runtime_error("Test has not been run yet.");
    }
    return !mFailed;
}

bool Testable::threwException() const { return mThrewException; }

std::vector<Testable::FailInfo> Testable::getFailInfos() const { return mFailInfos; }

std::string Testable::getName() const { return mTestName; }

bool Testable::runStage(void (Testable::*stage)(), std::string_view name) {
    try {
        (this->*stage)();
        return true;
    } catch (const AbortTest&) {
        // the failure has been recorded already
    } catch (...) {
        failWithException(std::current_exception(), false, std::source_location{},
                          "an exception left " + std::string(name) + "()");
    }
    return false;
}

void Testable::operator()() {
    mResultReady = false;
    mFailed = false;
    mThrewException = false;
    mFailInfos.clear();

    const bool isSetUp = runStage(&Testable::setup, "setup");
    mStartTime = std::chrono::steady_clock::now();
    if (isSetUp) {
        runStage(&Testable::run, "run");
    }
    mEndTime = std::chrono::steady_clock::now();
    runStage(&Testable::teardown, "teardown");

    mResultReady = true;
}

} // namespace PigeonPulse
