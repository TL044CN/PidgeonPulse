#include "TestController.hpp"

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
        report += collection->generateReport();
    }
    return report;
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
