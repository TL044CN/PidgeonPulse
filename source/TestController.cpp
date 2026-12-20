#include "TestController.hpp"

#include "Report.hpp"
#include "Version.hpp"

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

void TestController::runTests() {
    auto& controller = TestController::getInstance();
    for (auto& collection : controller.mTestCollections) {
        collection->runTests();
    }
}

std::string TestController::generateReport() {
    auto& controller = TestController::getInstance();
    std::string report = "PigeonPulse " + cProjectVersion.toString() + " Unit Test:\n";
    for (auto& collection : controller.mTestCollections) {
        // with a filter, leave out the collections which it does not touch
        if (!controller.mFilter.empty() && collection->selectedTests().empty()) continue;
        report += collection->generateReport();
    }
    return report;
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
