/**
 * @file Printing.hpp
 * @author TL044CN
 * @brief Comparison of values and their text for failure messages
 * @version 0.1
 * @date 2026-12-20
 *
 * @copyright Copyright (c) 2026
 *
 */
#pragma once

#include <concepts>
#include <cstddef>
#include <cstdlib>
#include <limits>
#include <memory>
#include <ostream>
#include <ranges>
#include <sstream>
#include <string>
#include <string_view>
#include <type_traits>
#include <typeinfo>
#include <utility>

#if __has_include(<cxxabi.h>)
#include <cxxabi.h>
#endif

namespace PigeonPulse::detail {

template<typename T>
concept CString = std::is_same_v<std::decay_t<T>, char*> || std::is_same_v<std::decay_t<T>, const char*>;

template<typename T>
concept Streamable = requires(std::ostream& stream, const T& value) { stream << value; };

template<typename T>
concept Number = std::integral<T> && !std::same_as<T, bool> && !std::same_as<T, char> && !std::same_as<T, wchar_t>
                 && !std::same_as<T, char8_t> && !std::same_as<T, char16_t> && !std::same_as<T, char32_t>;

/**
 * @brief Make the text of a C string, a character array does not need a terminator
 */
template<CString T>
std::string_view asText(const T& value) {
    if constexpr (std::is_array_v<T>) {
        const std::string_view all(value, std::extent_v<T>);
        return all.substr(0, all.find('\0'));
    } else {
        return value;
    }
}

/**
 * @brief Check for a null pointer. An array is never null.
 */
template<typename T>
bool isNull(const T& value) {
    if constexpr (std::is_pointer_v<T>) {
        return value == nullptr;
    } else {
        return false;
    }
}

/**
 * @brief Compare two values the way ASSERT_EQ does
 *
 * Integers of different signedness compare by value. C strings compare by their text.
 */
template<typename A, typename B>
bool equals(const A& a, const B& b) {
    if constexpr (Number<A> && Number<B>) {
        return std::cmp_equal(a, b);
    } else if constexpr (CString<A> && CString<B>) {
        if (isNull(a) || isNull(b)) return isNull(a) && isNull(b);
        return asText(a) == asText(b);
    } else {
        return static_cast<bool>(a == b);
    }
}

/**
 * @brief Make a readable name from type information
 *
 * GCC and Clang give a mangled name, which this function demangles.
 */
inline std::string typeName(const std::type_info& type) {
#if __has_include(<cxxabi.h>)
    int status = 0;
    const std::unique_ptr<char, void (*)(void*)> name(abi::__cxa_demangle(type.name(), nullptr, nullptr, &status),
                                                      std::free);
    if (status == 0) return name.get();
#endif
    return type.name();
}

/**
 * @brief Make the text of a value for a failure message
 */
template<typename T>
std::string print(const T& value) {
    if constexpr (std::is_same_v<T, std::nullptr_t>) {
        return "nullptr";
    } else if constexpr (std::is_same_v<T, bool>) {
        return value ? "true" : "false";
    } else if constexpr (std::is_same_v<T, char>) {
        return std::string("'") + value + "'";
    } else if constexpr (std::is_same_v<T, signed char> || std::is_same_v<T, unsigned char>) {
        return std::to_string(value);
    } else if constexpr (CString<T>) {
        if constexpr (std::is_pointer_v<T>) {
            if (value == nullptr) return "nullptr";
        }
        return '"' + std::string(asText(value)) + '"';
    } else if constexpr (std::is_pointer_v<std::decay_t<T>>
                         && !std::is_function_v<std::remove_pointer_t<std::decay_t<T>>>) {
        // a stream would read unsigned char* and signed char* as C strings, so show the address
        const volatile void* address = value;
        if (address == nullptr) return "nullptr";
        std::ostringstream stream;
        stream << const_cast<const void*>(address);
        return stream.str();
    } else if constexpr (std::is_convertible_v<const T&, std::string_view>) {
        return '"' + std::string(std::string_view(value)) + '"';
    } else if constexpr (Streamable<T>) {
        std::ostringstream stream;
        if constexpr (std::is_floating_point_v<T>) stream.precision(std::numeric_limits<T>::max_digits10);
        stream << value;
        return stream.str();
    } else if constexpr (std::is_enum_v<T>) {
        return print(static_cast<std::underlying_type_t<T>>(value));
    } else if constexpr (std::ranges::input_range<const T&>) {
        std::string text = "{";
        for (const auto& element : value) {
            if (text.size() > 1) text += ", ";
            text += print(element);
        }
        return text + "}";
    } else {
#if defined(__cpp_rtti) || defined(_CPPRTTI)
        return "<unprintable " + typeName(typeid(value)) + ">";
#else
        return "<unprintable>";
#endif
    }
}

} // namespace PigeonPulse::detail
