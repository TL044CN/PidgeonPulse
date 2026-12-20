/**
 * @file Version.hpp
 * @author TL044CN
 * @brief Version of the PigeonPulse Library
 * @version 0.1
 * @date 2026-12-20
 *
 * @copyright Copyright (c) 2026
 *
 */
#pragma once

#include <string>
#include <string_view>

namespace PigeonPulse {

/**
 * @brief The version of the library.
 *
 * CMake takes MAJOR and MINOR from the newest Git tag. PATCH is the number of commits since that tag.
 */
struct Version {
    int major;               ///< The major number.
    int minor;               ///< The minor number.
    int patch;               ///< The number of commits since the tag.
    std::string_view commit; ///< The short hash of the commit, or "unknown".

    /**
     * @brief Make the text of the version
     *
     * @return std::string the text "major.minor.patch", for example "4.1.3"
     */
    std::string toString() const;
};

/**
 * @brief The version of this library. CMake sets it when it configures the project.
 */
extern const Version cProjectVersion;

} // namespace PigeonPulse
