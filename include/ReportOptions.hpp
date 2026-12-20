/**
 * @file ReportOptions.hpp
 * @author TL044CN
 * @brief How the text report looks
 * @version 0.1
 * @date 2026-12-20
 *
 * @copyright Copyright (c) 2026
 *
 */
#pragma once

namespace PigeonPulse {

/**
 * @brief How the text report looks. The default is plain text with the failed tests only.
 */
struct ReportOptions {
    bool verbose = false; ///< Also list passed tests, and show how long the tests took.
    bool color = false;   ///< Color the output with ANSI escape sequences.
};

} // namespace PigeonPulse
