#include "SettingsValueParsing.h"

#include <cctype>
#include <cstddef>
#include <initializer_list>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>

#pragma warning(push, 0)
#include <yaml-cpp/yaml.h>
#pragma warning(pop)

#include "Logger/Logger.h"

namespace SettingsDetail
{

BraceStyle parse_brace_style(const std::string& value, const std::string_view style_name)
{
    if (std::string_view(value) == KEEP_STYLE)
    {
        return BraceStyle::Keep;
    }

    if (std::string_view(value) == ATTACH_STYLE)
    {
        return BraceStyle::Attach;
    }

    if (std::string_view(value) == ALLMAN_STYLE)
    {
        return BraceStyle::Allman;
    }

    throw std::runtime_error("Unknown " + std::string(style_name) + " style: " + value);
}

LineEndingStyle parse_line_ending_style(const std::string& value)
{
    if (std::string_view(value) == LF_STYLE)
    {
        return LineEndingStyle::Lf;
    }

    if (std::string_view(value) == CRLF_STYLE)
    {
        return LineEndingStyle::Crlf;
    }

    if (std::string_view(value) == KEEP_STYLE)
    {
        return LineEndingStyle::Keep;
    }

    if (std::string_view(value) == NORMALIZE_STYLE)
    {
        return LineEndingStyle::Normalize;
    }

    throw std::runtime_error("Unknown line endings style: " + value);
}

NamespaceStyle parse_namespace_style(const std::string& value)
{
    if (std::string_view(value) == NAMESPACE_INDENT_KEEP_STYLE)
    {
        return NamespaceStyle::Keep;
    }

    if (std::string_view(value) == NAMESPACE_INDENT_INDENT_STYLE)
    {
        return NamespaceStyle::Indent;
    }

    if (std::string_view(value) == NAMESPACE_INDENT_NO_INDENT_STYLE)
    {
        return NamespaceStyle::NoIndent;
    }

    throw std::runtime_error("Unknown namespace style: " + value);
}

FinalNewlineStyle parse_final_newline_style(const std::string& value)
{
    if (std::string_view(value) == KEEP_STYLE)
    {
        return FinalNewlineStyle::Keep;
    }

    if (std::string_view(value) == ADD_STYLE)
    {
        return FinalNewlineStyle::Add;
    }

    if (std::string_view(value) == REMOVE_STYLE)
    {
        return FinalNewlineStyle::Remove;
    }

    throw std::runtime_error("Unknown final newline style: " + value);
}

TypeModifierSpacing parse_type_modifier_spacing(const std::string& value, const std::string_view key_name)
{
    if (std::string_view(value) == KEEP_STYLE)
    {
        return TypeModifierSpacing::Keep;
    }

    if (std::string_view(value) == LEFT_STYLE)
    {
        return TypeModifierSpacing::Left;
    }

    if (std::string_view(value) == MIDDLE_STYLE)
    {
        return TypeModifierSpacing::Middle;
    }

    if (std::string_view(value) == RIGHT_STYLE)
    {
        return TypeModifierSpacing::Right;
    }

    throw std::runtime_error("Unknown TypeModifiers." + std::string(key_name) + " style: " + value);
}

std::optional<bool> parse_optional_bool(const YAML::Node& node, const std::string_view key_name)
{
    if (!node || node.IsNull())
    {
        return std::nullopt;
    }

    if (!node.IsScalar())
    {
        throw std::runtime_error("spacing." + std::string(key_name) + " must be a boolean");
    }

    try
    {
        return node.as<bool>();
    }
    catch (const YAML::Exception&)
    {
        throw std::runtime_error("spacing." + std::string(key_name) + " must be a boolean");
    }
}

bool equals_case_insensitive(const std::string_view lhs, const std::string_view rhs)
{
    if (lhs.size() != rhs.size())
    {
        return false;
    }

    for (std::size_t i = 0; i < lhs.size(); ++i)
    {
        const auto left  = static_cast<unsigned char>(lhs[i]);
        const auto right = static_cast<unsigned char>(rhs[i]);

        if (std::tolower(left) != std::tolower(right))
        {
            return false;
        }
    }

    return true;
}

void warn_unknown_keys
(
      const YAML::Node& node
    , const std::string& section
    , std::initializer_list<std::string_view> known_keys
)
{
    for (const auto& entry : node)
    {
        const auto key = entry.first.as<std::string>();
        const std::string full_key = section.empty() ? key : section + "." + key;

        bool is_known = false;
        for (const std::string_view known_key : known_keys)
        {
            if (std::string_view(key) == known_key)
            {
                is_known = true;
                break;
            }

            if (equals_case_insensitive(key, known_key))
            {
                throw std::runtime_error("Unknown settings key: " + full_key + " (did you mean '" + std::string(known_key) + "'?)");
            }
        }

        if (!is_known)
        {
            LOG_WARN(std::string("Unknown settings key: ") + full_key);
        }
    }
}

}  // namespace SettingsDetail
