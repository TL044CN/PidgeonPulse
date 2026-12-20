/**
 * @file TestListener.hpp
 * @author TL044CN
 * @brief Follow the tests while they run
 * @version 0.1
 * @date 2026-12-20
 *
 * @copyright Copyright (c) 2026
 *
 */
#pragma once

#include "Testable.hpp"

#include <functional>
#include <string>

namespace PigeonPulse {

/**
 * @brief Called before and after each test
 *
 * The first parameter is the full name, "collection.name". The last one is false before the test and true
 * after it, when the test has a result.
 */
using TestListener = std::function<void(const std::string& name, const Testable& test, bool finished)>;

} // namespace PigeonPulse
