/**
 * @file TestCollection.hpp
 * @author TL044CN
 * @brief
 * @version 0.2
 * @date 2024-04-18
 *
 * @copyright Copyright (c) 2024
 *
 */

#pragma once
#include "ReportOptions.hpp"
#include "TestListener.hpp"
#include "Testable.hpp"

#include <cstddef>
#include <memory>
#include <ostream>
#include <string>
#include <vector>

namespace PigeonPulse {

/**
 * @brief A collection of tests
 */
class TestCollection {
private:
    std::vector<Testable*> mTests;
    std::vector<std::unique_ptr<Testable>> mOwnedTests;
    std::string mTestCollectionName;
    std::vector<std::string> mFilter;

    bool isSelected(const Testable& test) const;
    static void runTest(Testable& test, const std::string& collection, const TestListener& listener);

protected:
    /**
     * @brief Create a report for a failed test
     * 
     * @param test the test that failed
     * @param options how the report looks
     * @return std::string the report
     */
    static std::string createFailReport(Testable* test, const ReportOptions& options);

public:
    /**
     * @brief Construct a new Test Collection object
     * 
     * @param name the name of the collection
     */
    explicit TestCollection(std::string name);

    /**
     * @brief Add a test to the collection
     *
     * The collection does not own the test, it has to outlive the collection.
     *
     * @throws std::invalid_argument if test is a null pointer
     * @param test the test to add
     */
    void addTest(Testable* test);

    /**
     * @brief Add a test to the collection, which the collection then owns
     *
     * @param test the test to add
     * @throws std::invalid_argument if test is a null pointer
     */
    void addOwnedTest(std::unique_ptr<Testable> test);

    /**
     * @brief Run all selected tests that have no result yet, in the order they were added
     *
     * @param listener called before and after each test, can be empty
     */
    void runTests(const TestListener& listener = {});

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
    void runAndReport(std::ostream& out, const ReportOptions& options = {}, const TestListener& listener = {});

    /**
     * @brief Generate a report of the test results, running pending tests first
     *
     * @param options how the report looks
     * @return std::string the report
     */
    std::string generateReport(const ReportOptions& options = {});

    /**
     * @brief Select tests by name. Only selected tests run, count and show in reports.
     *
     * A pattern is compared with "collection.name". * stands for any text and ? for one character.
     *
     * @param patterns a test is selected if one pattern matches, an empty list selects all tests
     */
    void setFilter(std::vector<std::string> patterns);

    /**
     * @brief Get the tests which the filter selects
     *
     * @return std::vector<const Testable*> the tests, in the order they were added
     */
    std::vector<const Testable*> selectedTests() const;

    /**
     * @brief Get the number of selected tests that have run and failed
     *
     * @return std::size_t the number of failed tests
     */
    std::size_t failedCount() const;

    /**
     * @brief Get the name of the collection
     * 
     * @return std::string the name
     */
    inline std::string getName() const { return mTestCollectionName; }
};

} // namespace PigeonPulse
