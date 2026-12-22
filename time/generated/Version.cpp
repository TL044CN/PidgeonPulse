#include "Version.hpp"

namespace Tern {

const Version cProjectVersion{4, 5, 0, "5b740f9"};

std::string Version::toString() const {
    return std::to_string(major) + "." + std::to_string(minor) + "." + std::to_string(patch);
}

} // namespace Tern
