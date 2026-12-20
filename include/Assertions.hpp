/**
 * @file Assertions.hpp
 * @author TL044CN
 * @brief Assertion macros for use inside a PigeonPulse::Testable
 * @version 0.1
 * @date 2026-12-20
 *
 * @copyright Copyright (c) 2026
 *
 */
#pragma once

#include <source_location>

/// @brief Fail the test and leave it if the condition is false.
#define ASSERT_TRUE(...)                                                                                               \
    this->assertTrue(static_cast<bool>(__VA_ARGS__), std::source_location::current(), "ASSERT_TRUE(" #__VA_ARGS__ ")")

/// @brief Fail the test and leave it if the condition is true.
#define ASSERT_FALSE(...)                                                                                              \
    this->assertFalse(static_cast<bool>(__VA_ARGS__), std::source_location::current(), "ASSERT_FALSE(" #__VA_ARGS__ ")")

/// @brief Fail the test and leave it if the values are not equal.
#define ASSERT_EQ(a, b) this->assertEq((a), (b), std::source_location::current(), "ASSERT_EQ(" #a ", " #b ")")

/// @brief Fail the test and leave it if the values are equal.
#define ASSERT_NE(a, b) this->assertNe((a), (b), std::source_location::current(), "ASSERT_NE(" #a ", " #b ")")

/// @brief Fail the test and leave it if the statement does not throw the exception type.
#define ASSERT_THROW(statement, Exception)                                                                             \
    this->template assertThrow<Exception>([&] { statement; }, std::source_location::current(),                         \
                                          "ASSERT_THROW(" #statement ", " #Exception ")")

/// @brief Fail the test and leave it if the statement does not throw.
#define ASSERT_ANY_THROW(...)                                                                                          \
    this->assertAnyThrow([&] { __VA_ARGS__; }, std::source_location::current(), "ASSERT_ANY_THROW(" #__VA_ARGS__ ")")

/// @brief Fail the test and leave it if the statement throws.
#define ASSERT_NO_THROW(...)                                                                                           \
    this->assertNoThrow([&] { __VA_ARGS__; }, std::source_location::current(), "ASSERT_NO_THROW(" #__VA_ARGS__ ")")
