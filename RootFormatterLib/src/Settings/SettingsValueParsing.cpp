#include "SettingsValueParsing.h"

#include <cctype>
#include <cstddef>
#include <cstdint>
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

std::size_t parse_count
(
      const YAML::Node& node
    , const std::string_view section
    , const std::string_view key_name
    , const std::size_t default_value
)
{
    const std::string full_key = std::string(section) + "." + std::string(key_name);

    if (!node || node.IsNull())
    {
        return default_value;
    }

    if (!node.IsScalar())
    {
        throw std::runtime_error(full_key + " must be an integer");
    }

    // Parsed as a signed whole number: a negative value and a fraction
    // are rejected explicitly instead of being truncated or wrapped around.
    std::int64_t value = 0;

    try
    {
        value = node.as<std::int64_t>();
    }
    catch (const YAML::Exception&)
    {
        throw std::runtime_error(full_key + " must be an integer");
    }

    if (value < 0 || static_cast<std::uint64_t>(value) > Settings::MAX_BLANK_LINES)
    {
        throw std::runtime_error(full_key + " must be between 0 and " + std::to_string(Settings::MAX_BLANK_LINES));
    }

    return static_cast<std::size_t>(value);
}

bool parse_bool
(
      const YAML::Node& node
    , const std::string_view section
    , const std::string_view key_name
    , const bool default_value
)
{
    if (!node || node.IsNull())
    {
        return default_value;
    }

    const std::string full_key = std::string(section) + "." + std::string(key_name);

    if (!node.IsScalar())
    {
        throw std::runtime_error(full_key + " must be a boolean");
    }

    try
    {
        return node.as<bool>();
    }
    catch (const YAML::Exception&)
    {
        throw std::runtime_error(full_key + " must be a boolean");
    }
}

ParsedBlankLines parse_blank_lines_section(const YAML::Node& node)
{
    if (!node.IsMap())
    {
        throw std::runtime_error("'blanklines' must be a YAML mapping");
    }

    ParsedBlankLines parsed;
    BlankLinesSettings& blank_lines = parsed.blank_lines;

    const auto read_count = [&](const std::string_view key, const std::size_t current)
    {
        return parse_count(node[std::string(key)], BLANK_LINES_SECTION, key, current);
    };

    const auto read_bool = [&](const std::string_view key, const bool current)
    {
        return parse_bool(node[std::string(key)], BLANK_LINES_SECTION, key, current);
    };

    blank_lines.keep_max_in_declarations = read_count(KEEP_MAX_IN_DECLARATIONS_KEY, blank_lines.keep_max_in_declarations);
    blank_lines.keep_max_in_code         = read_count(KEEP_MAX_IN_CODE_KEY, blank_lines.keep_max_in_code);
    blank_lines.remove_after_open_brace_in_declarations = read_bool
    (
          REMOVE_AFTER_OPEN_BRACE_IN_DECLARATIONS_KEY
        , blank_lines.remove_after_open_brace_in_declarations
    );
    blank_lines.remove_before_close_brace_in_declarations = read_bool
    (
          REMOVE_BEFORE_CLOSE_BRACE_IN_DECLARATIONS_KEY
        , blank_lines.remove_before_close_brace_in_declarations
    );
    blank_lines.remove_after_open_brace_in_code = read_bool
    (
          REMOVE_AFTER_OPEN_BRACE_IN_CODE_KEY
        , blank_lines.remove_after_open_brace_in_code
    );
    blank_lines.remove_before_close_brace_in_code = read_bool
    (
          REMOVE_BEFORE_CLOSE_BRACE_IN_CODE_KEY
        , blank_lines.remove_before_close_brace_in_code
    );

    if (const YAML::Node final_newline_node = node[std::string(FINAL_NEWLINE_KEY)])
    {
        if (!final_newline_node.IsScalar())
        {
            throw std::runtime_error("'finalnewline' must be a scalar");
        }

        parsed.final_newline = parse_final_newline_style(final_newline_node.as<std::string>());
    }

    if (const YAML::Node counts = node[std::string(COUNT_OF_BLANK_LINES_KEY)])
    {
        if (!counts.IsMap())
        {
            throw std::runtime_error("'blanklines.countofblanklines' must be a YAML mapping");
        }

        BlankLineCounts& values = blank_lines.count_of_blank_lines;
        const std::string section = std::string(BLANK_LINES_SECTION) + "." + std::string(COUNT_OF_BLANK_LINES_KEY);

        const auto read_value = [&](const std::string_view key, const std::size_t current)
        {
            return parse_count(counts[std::string(key)], section, key, current);
        };

        values.around_class_struct_enum_definition       = read_value(AROUND_CLASS_STRUCT_ENUM_KEY, values.around_class_struct_enum_definition);
        values.around_function_declarations              = read_value(AROUND_FUNCTION_DECLARATIONS_KEY, values.around_function_declarations);
        values.around_function_definitions               = read_value(AROUND_FUNCTION_DEFINITIONS_KEY, values.around_function_definitions);
        values.around_single_line_function_definition    = read_value(AROUND_SINGLE_LINE_FUNCTION_KEY, values.around_single_line_function_definition);
        values.around_namespaces                         = read_value(AROUND_NAMESPACES_KEY, values.around_namespaces);
        values.around_other_definitions_and_declarations = read_value(AROUND_OTHER_KEY, values.around_other_definitions_and_declarations);
        values.before_access_specifier                   = read_value(BEFORE_ACCESS_SPECIFIER_KEY, values.before_access_specifier);
        values.after_access_specifier                    = read_value(AFTER_ACCESS_SPECIFIER_KEY, values.after_access_specifier);

        warn_unknown_keys
        (
              counts
            , section
            , {
                  AROUND_CLASS_STRUCT_ENUM_KEY
                , AROUND_FUNCTION_DECLARATIONS_KEY
                , AROUND_FUNCTION_DEFINITIONS_KEY
                , AROUND_SINGLE_LINE_FUNCTION_KEY
                , AROUND_NAMESPACES_KEY
                , AROUND_OTHER_KEY
                , BEFORE_ACCESS_SPECIFIER_KEY
                , AFTER_ACCESS_SPECIFIER_KEY
              }
        );
    }

    warn_unknown_keys
    (
          node
        , std::string(BLANK_LINES_SECTION)
        , {
              FINAL_NEWLINE_KEY
            , KEEP_MAX_IN_DECLARATIONS_KEY
            , KEEP_MAX_IN_CODE_KEY
            , REMOVE_AFTER_OPEN_BRACE_IN_DECLARATIONS_KEY
            , REMOVE_BEFORE_CLOSE_BRACE_IN_DECLARATIONS_KEY
            , REMOVE_AFTER_OPEN_BRACE_IN_CODE_KEY
            , REMOVE_BEFORE_CLOSE_BRACE_IN_CODE_KEY
            , COUNT_OF_BLANK_LINES_KEY
          }
    );

    return parsed;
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
