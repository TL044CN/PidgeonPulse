/**
 * @file ProgressBar.hpp
 * @author TL044CN
 * @brief A status line at the bottom of the terminal
 * @version 0.1
 * @date 2026-12-20
 *
 * @copyright Copyright (c) 2026
 *
 */
#pragma once

#include <cstddef>
#include <ostream>
#include <string>
#include <string_view>

namespace PigeonPulse::detail {

/**
 * @brief Make the text of the status line, for example "[####----] 2/4, 1 failed: math.addition"
 *
 * @param done number of finished tests
 * @param total number of tests
 * @param failed number of failed tests
 * @param name name of the current test
 * @param width the text is cut to this many characters
 */
std::string progressLine(std::size_t done, std::size_t total, std::size_t failed, std::string_view name,
                         std::size_t width);

/**
 * @brief Keeps a status line in the last row of the terminal, other output scrolls above it
 *
 * Works on the terminal behind the standard output. Does nothing if that terminal has no known size. The
 * terminal is restored by the destructor, and also if the program exits or receives a fatal signal.
 */
class ProgressBar {
public:
    /**
     * @param out stream which writes to the standard output
     * @param color color the line green, or red after a failure
     */
    ProgressBar(std::ostream& out, bool color);
    ~ProgressBar();

    ProgressBar(const ProgressBar&) = delete;
    ProgressBar& operator=(const ProgressBar&) = delete;

    /// @brief Draw the line. The parameters are those of progressLine().
    void show(std::size_t done, std::size_t total, std::size_t failed, std::string_view name);

private:
    std::ostream& mOut;
    bool mColor;
    int mRows = 0;
};

} // namespace PigeonPulse::detail
