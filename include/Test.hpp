/**
 * @file Test.hpp
 * @author TL044CN
 * @brief TEST and TEST_F macros, which define and register a test in one step
 * @version 0.1
 * @date 2026-12-20
 *
 * @copyright Copyright (c) 2026
 *
 */
#pragma once

#include "TestController.hpp"

#include <memory>
#include <type_traits>
#include <utility>

namespace PigeonPulse::detail {

/**
 * @brief Creates a test and adds it to a collection of the TestController
 */
struct TestRegistrar {
    /**
     * @brief Create and register a test of the given type
     *
     * @tparam T the test class
     * @param collection name of the collection, it is created if it does not exist
     * @param name name of the test
     * @return true always, so that the call can initialize a static variable
     */
    template<typename T>
    static bool add(const char* collection, const char* name) {
        static_assert(std::is_base_of_v<Testable, T>, "The fixture of TEST_F must derive from PigeonPulse::Testable");
        auto test = std::make_unique<T>();
        test->mTestName = name;
        TestController::addTestCollection(collection).addOwnedTest(std::move(test));
        return true;
    }
};

} // namespace PigeonPulse::detail

/// @brief Implementation of TEST and TEST_F, do not use it directly.
#define PIGEON_PULSE_TEST_IMPL(base, collection, name)                                                                 \
    namespace {                                                                                                        \
    struct collection##_##name##_Test : base { void run() override; };                                                 \
    [[maybe_unused]] const bool collection##_##name##_registered =                                                     \
        ::PigeonPulse::detail::TestRegistrar::add<collection##_##name##_Test>(#collection, #name);                     \
    }                                                                                                                  \
    void collection##_##name##_Test::run()

/**
 * @brief Define a test and add it to a collection. The body of the test follows the macro.
 */
#define TEST(collection, name) PIGEON_PULSE_TEST_IMPL(::PigeonPulse::Testable, collection, name)

/**
 * @brief Like TEST, for a test which uses a fixture. The collection has the name of the fixture.
 */
#define TEST_F(fixture, name) PIGEON_PULSE_TEST_IMPL(fixture, fixture, name)
