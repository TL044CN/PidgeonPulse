/**
 * @file TestController.hpp
 * @author TL044CN
 * @brief 
 * @version 0.2
 * @date 2024-04-18
 * 
 * @copyright Copyright (c) 2024
 * 
 */
#pragma once
#include "Singleton.hpp"
#include "TestCollection.hpp"

#include <cstddef>
#include <memory>
#include <string>
#include <vector>

namespace PigeonPulse {

/**
 * @brief The main Controller of the Test System
 *
 * Manages the TestCollections, generates reports, and runs the tests
 */
class TestController : Singleton<TestController> {
private:
    std::vector<std::unique_ptr<TestCollection>> mTestCollections;

    friend Singleton<TestController>;
    TestController() = default;

public:
    /**
     * @brief Get the TestCollection with this name, it is created if it does not exist
     *
     * @param name the name of the TestCollection
     * @return TestCollection& the TestCollection
     */
    static TestCollection& addTestCollection(std::string name);

    /**
     * @brief Runs the Tests
     */
    static void runTests();

    /**
     * @brief Generate a report of the tests
     *
     * @return std::string the report
     */
    static std::string generateReport();

    /**
     * @brief Get the number of tests that have run and failed, over all collections
     *
     * @return std::size_t the number of failed tests
     */
    static std::size_t failedCount();

    /**
     * @brief Get a TestCollection by name
     *
     * @param name the name of the TestCollection
     * @return TestCollection& the TestCollection
     */
    static TestCollection& getTestCollection(const std::string& name);
};
} // namespace PigeonPulse
