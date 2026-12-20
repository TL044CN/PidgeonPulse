#include "Testable.hpp"

#include <stdexcept>
#include <utility>

namespace PigeonPulse {

Testable::Testable(std::string name): mTestName(std::move(name)) {}

void Testable::setup() {}
void Testable::teardown() {}

void Testable::fail(bool fatal, std::source_location location) {
    mFailed = true;
    mFailInfos.push_back({location, nullptr});
    if (fatal) {
        throw AbortTest{};
    }
}

void Testable::failWithException(std::exception_ptr exception, bool fatal, std::source_location location) {
    mFailed = true;
    mThrewException = true;
    mFailInfos.push_back({location, std::move(exception)});
    if (fatal) {
        throw AbortTest{};
    }
}

void Testable::assertTrue(bool condition, std::source_location location) {
    if (!condition) {
        fail(true, location);
    }
}

void Testable::assertFalse(bool condition, std::source_location location) {
    if (condition) {
        fail(true, location);
    }
}

std::chrono::duration<double> Testable::getDuration() const {
    if (!mResultReady) {
        throw std::runtime_error("Test has not been run yet.");
    }
    return mEndTime - mStartTime;
}

bool Testable::resultReady() const {
    return mResultReady;
}

bool Testable::getResult() const {
    if (!mResultReady) {
        throw std::runtime_error("Test has not been run yet.");
    }
    return !mFailed;
}

bool Testable::threwException() const {
    return mThrewException;
}

std::vector<Testable::FailInfo> Testable::getFailInfos() const {
    return mFailInfos;
}

std::string Testable::getName() const {
    return mTestName;
}

bool Testable::runStage(void (Testable::*stage)(), const std::source_location& location) {
    try {
        (this->*stage)();
        return true;
    } catch (const AbortTest&) {
        // the failure has been recorded already
    } catch (...) {
        failWithException(std::current_exception(), false, location);
    }
    return false;
}

void Testable::operator()() {
    mResultReady = false;
    mFailed = false;
    mThrewException = false;
    mFailInfos.clear();

    const bool isSetUp = runStage(&Testable::setup, std::source_location::current());
    mStartTime = std::chrono::steady_clock::now();
    if (isSetUp) {
        runStage(&Testable::run, std::source_location::current());
    }
    mEndTime = std::chrono::steady_clock::now();
    runStage(&Testable::teardown, std::source_location::current());

    mResultReady = true;
}

} // namespace PigeonPulse
