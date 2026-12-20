#include "TestCollection.hpp"

#include <algorithm>
#include <ranges>
#include <stdexcept>
#include <utility>

namespace PigeonPulse {

TestCollection::TestCollection(std::string name) : mTestCollectionName(std::move(name)) {}

std::string TestCollection::createFailReport(Testable* test) {
    std::string report = "\tTest failed: " + test->getName() + "\n";

    for (auto& failInfo : test->getFailInfos()) {
        if (failInfo.location.line() != 0) {
            report += std::string("\t File: ") + failInfo.location.file_name() + ":"
                      + std::to_string(failInfo.location.line()) + "\n";
        }
        for (const auto line : std::views::split(failInfo.message, '\n')) {
            if (!failInfo.message.empty()) report += "\t " + std::string(line.begin(), line.end()) + "\n";
        }
        if (failInfo.exception) {
            try {
                std::rethrow_exception(failInfo.exception);
            } catch (const std::exception& e) {
                report += std::string("\t Exception: ") + e.what() + "\n";
            } catch (...) {
                report += "\t Exception: Unknown exception\n";
            }
        }
        report += "\n";
    }

    return report;
}

void TestCollection::addTest(Testable* test) {
    if (test == nullptr) {
        throw std::invalid_argument("Test must not be null");
    }
    mTests.push_back(test);
}

void TestCollection::addOwnedTest(std::unique_ptr<Testable> test) {
    addTest(test.get());
    mOwnedTests.push_back(std::move(test));
}

void TestCollection::runTests() {
    for (auto* test : mTests) {
        if (!test->resultReady()) {
            (*test)();
        }
    }
}

std::size_t TestCollection::failedCount() const {
    return static_cast<std::size_t>(
        std::ranges::count_if(mTests, [](const Testable* test) { return test->resultReady() && !test->getResult(); }));
}

std::string TestCollection::generateReport() {
    runTests();

    std::string report = "Test Collection: " + mTestCollectionName + "\n";

    for (auto* test : mTests) {
        if (!test->getResult()) {
            report += createFailReport(test);
        }
    }

    report += "Stats: failed " + std::to_string(failedCount()) + " of " + std::to_string(mTests.size()) + " tests\n";

    return report;
}

} // namespace PigeonPulse
