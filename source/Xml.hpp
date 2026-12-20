/**
 * @file Xml.hpp
 * @author TL044CN
 * @brief Minimal XML output
 * @version 0.1
 * @date 2026-12-20
 *
 * @copyright Copyright (c) 2026
 *
 */
#pragma once

#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace PigeonPulse::detail {

/**
 * @brief Make text safe for XML
 *
 * Replaces markup characters by references. Replaces bytes that are not valid UTF-8, and characters that
 * XML 1.0 does not allow, by U+FFFD.
 *
 * @param text the text, in UTF-8
 * @param inAttribute also encode quotes and line breaks, which an attribute value needs
 */
std::string escapeXml(std::string_view text, bool inAttribute = false);

/**
 * @brief An XML element with attributes, and either text or child elements
 */
class XmlElement {
private:
    std::string mName;
    std::vector<std::pair<std::string, std::string>> mAttributes;
    std::string mText;
    std::vector<XmlElement> mChildren;

public:
    /// @brief Make an element with this tag name.
    explicit XmlElement(std::string name) : mName(std::move(name)) {}

    /// @brief Add an attribute. The value is escaped on output.
    void setAttribute(std::string name, std::string value) {
        mAttributes.emplace_back(std::move(name), std::move(value));
    }

    /// @brief Set the text of the element. The text is escaped on output.
    void setText(std::string text) { mText = std::move(text); }

    /// @brief Add a child element.
    void addChild(XmlElement child) { mChildren.push_back(std::move(child)); }

    /// @brief Make the XML text of this element and its children, indented by two spaces per level.
    std::string toString(std::size_t depth = 0) const;
};

} // namespace PigeonPulse::detail
