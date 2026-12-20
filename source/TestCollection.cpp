#include "TestCollection.hpp"

namespace PigeonPulse {

TestCollection::TestCollection(std::string name): mTestCollectionName(std::move(name)) {
    mThreadPool.pause();
}

TestCollection::~TestCollection() = default;

std::string TestCollection::createFailReport(Testable* test) {
    std::string report = "\tTest failed: " + test->get_name() + "\n";

    for (auto& failInfo : test->get_fail_infos()) {
        if (failInfo.file != nullptr) {
            report += "\t File: " + std::string(failInfo.file) + ":" + std::to_string(failInfo.line) + "\n";
        } else {
            report += "\t File: <unknown>\n";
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
    mTests.push_back(test);
    mTestFutures.push_back(mThreadPool.queueJob(
        [test]() {
            (*test)();
        })
    );
}

void TestCollection::runTests() {
    mThreadPool.resume();

    for (auto& future : mTestFutures) {
        future.wait();
    }
}

std::string TestCollection::generateReport() {
    std::string report = "Test Collection: " + mTestCollectionName + "\n";

    if (mThreadPool.hasTasks()) {
        runTests();
    }

    uint32_t testCount = static_cast<uint32_t>(mTests.size());
    uint32_t failedCount = 0;

    for (auto& test : mTests) {
        if (!test->get_result()) {
            failedCount++;
            report += createFailReport(test);
        }
    }

    report += "Stats: failed " + std::to_string(failedCount) + " of " + std::to_string(testCount) + " tests\n";

    return report;
}

} // namespace PigeonPulse
