/**
 * @file Report.hpp
 * @author TL044CN
 * @brief Parts which the text report and the JUnit report share
 * @version 0.1
 * @date 2026-12-20
 *
 * @copyright Copyright (c) 2026
 *
 */
#pragma once

#include "TestCollection.hpp"

#include <memory>
#include <string>
#include <string_view>
#include <vector>

namespace Tern::detail {

/**
 * @brief The lines which describe one failure: location, message and exception
 */
std::vector<std::string> describeFailure(const Testable::FailInfo& failInfo);

/** @brief ANSI codes for paint() */
inline constexpr std::string_view cBold = "1";
inline constexpr std::string_view cRed = "31";   ///< Red text, for failures.
inline constexpr std::string_view cGreen = "32"; ///< Green text, for success.

/**
 * @brief Color a text with an ANSI code, if color is wanted
 */
std::string paint(std::string_view text, std::string_view code, bool color);

/**
 * @brief Make the text of a duration, for example "0.012 ms"
 */
std::string milliseconds(double seconds);

/**
 * @brief Make the JUnit XML document of the selected tests. All of them must have a result.
 */
std::string junitReport(const std::vector<std::unique_ptr<TestCollection>>& collections);

/**
 * @brief Make the JUnit XML document of a run which did not finish: one test case with an error
 */
std::string unfinishedReport();

} // namespace Tern::detail
