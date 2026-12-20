#include "TestCollection.hpp"

#include <algorithm>
#include <stdexcept>
#include <utility>

namespace PigeonPulse {

TestCollection::TestCollection(std::string name): mTestCollectionName(std::move(name)) {}

std::string TestCollection::createFailReport(Testable* test) {
    std::string report = "\tTest failed: " + test->get_name() + "\n";

    for (auto& failInfo : test->get_fail_infos()) {
        report += std::string("\t File: ") + failInfo.location.file_name() + ":" +
                  std::to_string(failInfo.location.line()) + "\n";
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

void TestCollection::runTests() {
    for (auto* test : mTests) {
        if (!test->result_ready()) {
            (*test)();
        }
    }
}

std::size_t TestCollection::failedCount() const {
    return static_cast<std::size_t>(std::ranges::count_if(
        mTests, [](const Testable* test) { return test->result_ready() && !test->get_result(); }));
}

std::string TestCollection::generateReport() {
    runTests();

    std::string report = "Test Collection: " + mTestCollectionName + "\n";

    for (auto* test : mTests) {
        if (!test->get_result()) {
            report += createFailReport(test);
        }
    }

    report += "Stats: failed " + std::to_string(failedCount()) + " of " + std::to_string(mTests.size()) + " tests\n";

    return report;
}

} // namespace PigeonPulse
