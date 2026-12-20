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
#include "Testable.hpp"

#include <cstddef>
#include <memory>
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

protected:
    /**
     * @brief Create a report for a failed test
     * 
     * @param test the test that failed
     * @return std::string the report
     */
    static std::string createFailReport(Testable* test);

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
     * @brief Run all tests in the collection that have no result yet, in the order they were added
     */
    void runTests();

    /**
     * @brief Generate a report of the test results, running pending tests first
     * 
     * @return std::string the report
     */
    std::string generateReport();

    /**
     * @brief Get the number of tests that have run and failed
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
