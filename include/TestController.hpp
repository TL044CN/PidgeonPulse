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
#include <ostream>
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
    std::vector<std::string> mFilter;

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
     *
     * @param listener called before and after each test, can be empty
     */
    static void runTests(const TestListener& listener = {});

    /**
     * @brief Generate a report of the tests
     *
     * @param options how the report looks
     * @return std::string the report
     */
    static std::string generateReport(const ReportOptions& options = {});

    /**
     * @brief Run the selected tests and write the report to the stream while they run
     *
     * The text is the same as generateReport() makes. Each test is written, and the stream is flushed,
     * when the test is done.
     *
     * @param out where the report goes
     * @param options how the report looks
     * @param listener called before and after each test that runs, can be empty
     */
    static void runAndReport(std::ostream& out, const ReportOptions& options = {}, const TestListener& listener = {});

    /**
     * @brief Make a JUnit XML report of the selected tests, running pending tests first
     *
     * @return std::string the XML document
     */
    static std::string generateJUnitReport();

    /**
     * @brief Select tests by name in all collections, also in collections that are added later
     *
     * @param patterns see TestCollection::setFilter()
     */
    static void setFilter(const std::vector<std::string>& patterns);

    /**
     * @brief Get the full names, "collection.name", of the selected tests
     *
     * @return std::vector<std::string> the names, in the order of the collections
     */
    static std::vector<std::string> selectedTestNames();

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
