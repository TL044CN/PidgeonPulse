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

void Testable::fail_with_exception(std::exception_ptr exception, bool fatal, std::source_location location) {
    mFailed = true;
    mThrewException = true;
    mFailInfos.push_back({location, std::move(exception)});
    if (fatal) {
        throw AbortTest{};
    }
}

void Testable::assert_true(bool condition, std::source_location location) {
    if (!condition) {
        fail(true, location);
    }
}

void Testable::assert_false(bool condition, std::source_location location) {
    if (condition) {
        fail(true, location);
    }
}

std::chrono::duration<double> Testable::get_duration() const {
    if (!mResultReady) {
        throw std::runtime_error("Test has not been run yet.");
    }
    return mEndTime - mStartTime;
}

bool Testable::result_ready() const {
    return mResultReady;
}

bool Testable::get_result() const {
    if (!mResultReady) {
        throw std::runtime_error("Test has not been run yet.");
    }
    return !mFailed;
}

bool Testable::threw_exception() const {
    return mThrewException;
}

std::vector<Testable::FailInfo> Testable::get_fail_infos() const {
    return mFailInfos;
}

std::string Testable::get_name() const {
    return mTestName;
}

bool Testable::run_stage(void (Testable::*stage)(), const std::source_location& location) {
    try {
        (this->*stage)();
        return true;
    } catch (const AbortTest&) {
        // the failure has been recorded already
    } catch (...) {
        fail_with_exception(std::current_exception(), false, location);
    }
    return false;
}

void Testable::operator()() {
    mResultReady = false;
    mFailed = false;
    mThrewException = false;
    mFailInfos.clear();

    const bool isSetUp = run_stage(&Testable::setup, std::source_location::current());
    mStartTime = std::chrono::steady_clock::now();
    if (isSetUp) {
        run_stage(&Testable::run, std::source_location::current());
    }
    mEndTime = std::chrono::steady_clock::now();
    run_stage(&Testable::teardown, std::source_location::current());

    mResultReady = true;
}

} // namespace PigeonPulse
