#include "Xml.hpp"

#include <cstddef>

namespace PigeonPulse::detail {

namespace {

constexpr std::string_view cReplacement = "\xEF\xBF\xBD";

/**
 * @brief Length of the valid UTF-8 sequence of an XML character at the start of the text, or 0
 */
std::size_t sequenceLength(std::string_view text) {
    const auto first = static_cast<unsigned char>(text.front());
    std::size_t length = 0;
    char32_t code = 0;
    char32_t smallest = 0;
    if (first < 0x80) {
        return (first >= 0x20 || first == '\t' || first == '\n' || first == '\r') ? 1 : 0;
    } else if ((first & 0xE0) == 0xC0) {
        length = 2;
        code = first & 0x1F;
        smallest = 0x80;
    } else if ((first & 0xF0) == 0xE0) {
        length = 3;
        code = first & 0x0F;
        smallest = 0x800;
    } else if ((first & 0xF8) == 0xF0) {
        length = 4;
        code = first & 0x07;
        smallest = 0x10000;
    } else {
        return 0;
    }
    if (text.size() < length) return 0;
    for (std::size_t i = 1; i < length; ++i) {
        const auto next = static_cast<unsigned char>(text[i]);
        if ((next & 0xC0) != 0x80) return 0;
        code = (code << 6) | (next & 0x3F);
    }
    const bool isSurrogate = code >= 0xD800 && code <= 0xDFFF;
    if (code < smallest || code > 0x10FFFF || isSurrogate || code == 0xFFFE || code == 0xFFFF) return 0;
    return length;
}

} // namespace

std::string escapeXml(std::string_view text, bool inAttribute) {
    std::string escaped;
    escaped.reserve(text.size());
    while (!text.empty()) {
        const std::size_t length = sequenceLength(text);
        if (length == 0) {
            escaped += cReplacement;
            text.remove_prefix(1);
            continue;
        }
        switch (text.front()) {
            case '&': escaped += "&amp;"; break;
            case '<': escaped += "&lt;"; break;
            case '>': escaped += "&gt;"; break;
            case '\r': escaped += "&#13;"; break;
            case '"': escaped += inAttribute ? "&quot;" : "\""; break;
            case '\n': escaped += inAttribute ? "&#10;" : "\n"; break;
            case '\t': escaped += inAttribute ? "&#9;" : "\t"; break;
            default: escaped += text.substr(0, length); break;
        }
        text.remove_prefix(length);
    }
    return escaped;
}

std::string XmlElement::toString(std::size_t depth) const {
    const std::string indent(2 * depth, ' ');
    std::string xml = indent + "<" + mName;
    for (const auto& [name, value] : mAttributes) {
        xml += " " + name + "=\"" + escapeXml(value, true) + "\"";
    }
    if (mChildren.empty() && mText.empty()) return xml + "/>\n";

    xml += ">";
    if (mChildren.empty()) return xml + escapeXml(mText) + "</" + mName + ">\n";

    xml += "\n";
    for (const auto& child : mChildren) {
        xml += child.toString(depth + 1);
    }
    return xml + indent + "</" + mName + ">\n";
}

} // namespace PigeonPulse::detail
