#include "TestController.hpp"

#include "Report.hpp"
#include "Version.hpp"

#include <sstream>
#include <stdexcept>

namespace PigeonPulse {

TestCollection& TestController::addTestCollection(std::string name) {
    auto& controller = TestController::getInstance();
    for (auto& collection : controller.mTestCollections) {
        if (collection->getName() == name) {
            return *collection;
        }
    }
    controller.mTestCollections.push_back(std::make_unique<TestCollection>(std::move(name)));
    controller.mTestCollections.back()->setFilter(controller.mFilter);
    return *controller.mTestCollections.back();
}

void TestController::runTests(const TestListener& listener) {
    auto& controller = TestController::getInstance();
    for (auto& collection : controller.mTestCollections) {
        collection->runTests(listener);
    }
}

void TestController::runAndReport(std::ostream& out, const ReportOptions& options, const TestListener& listener) {
    auto& controller = TestController::getInstance();
    out << "PigeonPulse " << cProjectVersion.toString() << " Unit Test:\n" << std::flush;
    std::size_t count = 0;
    double seconds = 0;
    for (auto& collection : controller.mTestCollections) {
        // with a filter, leave out the collections which it does not touch
        if (!controller.mFilter.empty() && collection->selectedTests().empty()) continue;
        collection->runAndReport(out, options, listener);
        for (const auto* test : collection->selectedTests()) {
            count++;
            seconds += test->getDuration().count();
        }
    }
    if (options.verbose) {
        const std::size_t failed = failedCount();
        out << detail::paint("Total: failed " + std::to_string(failed) + " of " + std::to_string(count) + " tests",
                             failed == 0 ? detail::cGreen : detail::cRed, options.color)
            << " (" << detail::milliseconds(seconds) << ")\n";
    }
    out << std::flush;
}

std::string TestController::generateReport(const ReportOptions& options) {
    std::ostringstream report;
    runAndReport(report, options);
    return report.str();
}

std::string TestController::generateJUnitReport() {
    runTests();
    return detail::junitReport(TestController::getInstance().mTestCollections);
}

void TestController::setFilter(const std::vector<std::string>& patterns) {
    auto& controller = TestController::getInstance();
    controller.mFilter = patterns;
    for (auto& collection : controller.mTestCollections) {
        collection->setFilter(patterns);
    }
}

std::vector<std::string> TestController::selectedTestNames() {
    std::vector<std::string> names;
    for (auto& collection : TestController::getInstance().mTestCollections) {
        for (const auto* test : collection->selectedTests()) {
            names.push_back(collection->getName() + "." + test->getName());
        }
    }
    return names;
}

std::size_t TestController::failedCount() {
    auto& controller = TestController::getInstance();
    std::size_t failed = 0;
    for (auto& collection : controller.mTestCollections) {
        failed += collection->failedCount();
    }
    return failed;
}

TestCollection& TestController::getTestCollection(const std::string& name) {
    auto& controller = TestController::getInstance();
    for (auto& collection : controller.mTestCollections) {
        if (collection->getName() == name) {
            return *collection;
        }
    }
    throw std::runtime_error("TestCollection not found");
}

} // namespace PigeonPulse
