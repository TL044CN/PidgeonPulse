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
#include <vector>

namespace PigeonPulse::detail {

/**
 * @brief The lines which describe one failure: location, message and exception
 */
std::vector<std::string> describeFailure(const Testable::FailInfo& failInfo);

/**
 * @brief Make the JUnit XML document of the selected tests. All of them must have a result.
 */
std::string junitReport(const std::vector<std::unique_ptr<TestCollection>>& collections);

} // namespace PigeonPulse::detail
