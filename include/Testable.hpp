/**
 * @file Testable.hpp
 * @author TL044CN
 * @brief
 * @version 0.2
 * @date 2024-04-17
 *
 * @copyright Copyright (c) 2024
 *
 */

#pragma once
#include "Assertions.hpp"
#include "Printing.hpp"

#include <chrono>
#include <exception>
#include <source_location>
#include <string>
#include <string_view>
#include <vector>

namespace PigeonPulse {

namespace detail {
struct TestRegistrar;
}

/**
 * Unit Test base class
 * @brief Unit Test base class
 *
 */
/**
  * @brief The Test class represents a base class for unit tests.
  *
  * This class provides a common interface for setting up, tearing down, and running tests.
  * Derived classes should implement the run() method to define the specific test logic.
  */
class Testable {
public:
    /**
     * @brief Information about a test failure.
     *
     * Contains where the failure was detected and, if one was thrown, the exception.
     */
    struct FailInfo {
        std::source_location location; ///< Where the failure was detected.
        std::exception_ptr exception;  ///< The exception, or null.
        std::string message;           ///< What failed, can have more than one line.
    };

private:
    /**
     * @brief Thrown to leave a test after a fatal failure.
     *
     * Deliberately not derived from std::exception, so that tests do not catch it by accident.
     */
    struct AbortTest {};

    friend struct detail::TestRegistrar;

    bool mResultReady = false;
    bool mFailed = false;
    bool mThrewException = false;
    std::chrono::steady_clock::time_point mStartTime;
    std::chrono::steady_clock::time_point mEndTime;
    std::string mTestName;
    std::vector<FailInfo> mFailInfos;

    /**
     * @brief Call one stage of the test and record everything it throws.
     *
     * @param stage the member function to call
     * @param location the location to report for an escaped exception
     * @return true the stage ran to its end
     */
    bool runStage(void (Testable::*stage)(), const std::source_location& location);

    /**
     * @brief Put the source text of an assertion in front of the details of its failure.
     */
    static std::string describe(std::string_view expression, const std::string& details);

protected:
    /**
     * @brief Construct a test without a name, for fixtures. TEST_F sets the name.
     */
    Testable() = default;

    /**
     * @brief Mark the test as failed.
     *
     * @param fatal whether to leave the test immediately.
     * @param location where the failure occurred, defaults to the caller.
     * @param message text for the report.
     */
    void fail(bool fatal = false, std::source_location location = std::source_location::current(),
              std::string message = {});

    /**
     * @brief Mark the test as failed with an exception.
     *
     * @param exception the exception that caused the failure, defaults to the one being handled.
     * @param fatal whether to leave the test immediately.
     * @param location where the failure occurred, defaults to the caller.
     * @param message text for the report.
     */
    void failWithException(std::exception_ptr exception = std::current_exception(), bool fatal = true,
                           std::source_location location = std::source_location::current(), std::string message = {});

    /**
     * @brief Assert that a condition is true.
     *
     * @param condition the condition to assert.
     * @param location where the assertion is, defaults to the caller.
     * @param expression source text of the assertion, for the report.
     */
    void assertTrue(bool condition, std::source_location location = std::source_location::current(),
                    std::string_view expression = {});

    /**
     * @brief Assert that a condition is false.
     *
     * @param condition the condition to assert.
     * @param location where the assertion is, defaults to the caller.
     * @param expression source text of the assertion, for the report.
     */
    void assertFalse(bool condition, std::source_location location = std::source_location::current(),
                     std::string_view expression = {});

    /**
     * @brief Assert that two values are equal.
     *
     * Integers of different signedness compare by value. C strings compare by their text.
     *
     * @tparam A the type of the first value.
     * @tparam B the type of the second value.
     * @param a the first value to compare.
     * @param b the second value to compare.
     * @param location where the assertion is, defaults to the caller.
     * @param expression source text of the assertion, for the report.
     */
    template<typename A, typename B>
    void assertEq(const A& a, const B& b, std::source_location location = std::source_location::current(),
                  std::string_view expression = {}) {
        if (!detail::equals(a, b)) {
            fail(true, location, describe(expression, "left: " + detail::print(a) + "\nright: " + detail::print(b)));
        }
    }

    /**
     * @brief Assert that two values are not equal.
     *
     * Compares like assertEq().
     *
     * @tparam A the type of the first value.
     * @tparam B the type of the second value.
     * @param a the first value to compare.
     * @param b the second value to compare.
     * @param location where the assertion is, defaults to the caller.
     * @param expression source text of the assertion, for the report.
     */
    template<typename A, typename B>
    void assertNe(const A& a, const B& b, std::source_location location = std::source_location::current(),
                  std::string_view expression = {}) {
        if (detail::equals(a, b)) {
            fail(true, location, describe(expression, "both: " + detail::print(a)));
        }
    }

    /**
     * @brief Assert that a function throws an exception of a specific type.
     *
     * @tparam Ex the type of the exception to expect.
     * @param function the function to call.
     * @param location where the assertion is, defaults to the caller.
     * @param expression source text of the assertion, for the report.
     */
    template<typename Ex, typename Func>
    void assertThrow(Func&& function, std::source_location location = std::source_location::current(),
                     std::string_view expression = {}) {
        try {
            function();
        } catch (const AbortTest&) {
            throw;
        } catch (const Ex&) {
            return;
        } catch (...) {
            failWithException(std::current_exception(), true, location, describe(expression, "threw a different type"));
        }
        fail(true, location, describe(expression, "nothing was thrown"));
    }

    /**
     * @brief Assert that a function does not throw an exception.
     *
     * @param function the function to call.
     * @param location where the assertion is, defaults to the caller.
     * @param expression source text of the assertion, for the report.
     */
    template<typename Func>
    void assertNoThrow(Func&& function, std::source_location location = std::source_location::current(),
                       std::string_view expression = {}) {
        try {
            function();
        } catch (const AbortTest&) {
            throw;
        } catch (...) {
            failWithException(std::current_exception(), true, location,
                              describe(expression, "an exception was thrown"));
        }
    }

    /**
     * @brief Assert that a function throws an exception.
     *
     * @param function the function to call.
     * @param location where the assertion is, defaults to the caller.
     * @param expression source text of the assertion, for the report.
     */
    template<typename Func>
    void assertAnyThrow(Func&& function, std::source_location location = std::source_location::current(),
                        std::string_view expression = {}) {
        try {
            function();
        } catch (const AbortTest&) {
            throw;
        } catch (...) {
            return;
        }
        fail(true, location, describe(expression, "nothing was thrown"));
    }

public:
    /**
     * @brief Construct a new Test object.
     *
     * This is the default constructor for the Test class.
     */
    explicit Testable(std::string name);

    /**
     * @brief Destroy the Test object.
     *
     * This is the destructor for the Test class.
     */
    virtual ~Testable() = default;

    /**
     * @brief Setup the test.
     *
     * This method is called before running the test.
     * Derived classes can override this method to perform any necessary setup operations.
     */
    virtual void setup();

    /**
     * @brief Teardown the test.
     *
     * This method is called after running the test.
     * Derived classes can override this method to perform any necessary cleanup operations.
     */
    virtual void teardown();

    /**
     * @brief Run the test.
     *
     * This method must be implemented by derived classes to define the specific test logic.
     * It should contain the code that executes the test and verifies the expected behavior.
     *
     */
    virtual void run() = 0;

    /**
     * @brief get the Duration of the test.
     *
     * @return std::chrono::duration<double> the duration of the test.
     */
    std::chrono::duration<double> getDuration() const;

    /**
     * @brief Check if the test was run.
     *
     * @return true test was run.
     * @return false test was not run.
     */
    bool resultReady() const;

    /**
     * @brief Get the result of the test.
     *
     * @return true the test passed.
     * @return false the test failed.
     */
    bool getResult() const;

    /**
     * @brief Check if the test threw an exception.
     *
     * @return true the test threw an exception.
     * @return false the test did not throw an exception.
     */
    bool threwException() const;

    /**
     * @brief Get all the fail infos.
     * 
     * @return std::vector<FailInfo> the fail infos.
     */
    std::vector<FailInfo> getFailInfos() const;

    /**
     * @brief Get the name of the test.
     *
     * @return std::string the name of the test.
     */
    std::string getName() const;

    /**
     * @brief Run the test.
     *
     * Calls setup(), run() and teardown(). Nothing thrown by them escapes, it is recorded
     * as a failure instead. run() is skipped if setup() did not finish, teardown() is always called.
     * Running a test again discards the previous result.
     */
    void operator()();
};

}
