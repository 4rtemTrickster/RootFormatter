#include "Settings.h"

#include <cstddef>
#include <exception>
#include <stdexcept>
#include <string>

#include "FileReader/FileReader.h"

namespace
{

void validate_indent_size(const std::size_t size)
{
    if (0 == size)
    {
        throw std::invalid_argument("Indent size must be positive");
    }

    if (size > Settings::MAX_INDENT_SIZE)
    {
        throw std::invalid_argument("Indent size is too large (max " + std::to_string(Settings::MAX_INDENT_SIZE) + ")");
    }
}

}  // namespace

Settings::Settings
(
      IndentStyle indent_style
    , std::size_t indent_size
    , BraceStyle brace_style
    , BraceStyle single_line_brace_style
    , LineEndingStyle line_ending
    , std::optional<bool> around_operators
    , std::optional<bool> after_comma
    , std::optional<bool> before_keyword_parens
    , std::optional<bool> inside_parentheses
    , std::optional<bool> inside_empty_parentheses
    , std::optional<bool> inside_braces
    , std::optional<bool> inside_empty_braces
    , std::optional<bool> inside_angle_brackets
    , std::optional<bool> inside_empty_angle_brackets
    , std::optional<bool> before_angle_brackets
    , TypeModifierSpacingSettings type_modifiers
    , NamespaceStyle namespace_style
    , FinalNewlineStyle final_newline
)
    : m_indent_style(indent_style)
    , m_indent_size(indent_size)
    , m_brace_style(brace_style)
    , m_single_line_brace_style(single_line_brace_style)
    , m_line_ending(line_ending)
    , m_around_operators(around_operators)
    , m_after_comma(after_comma)
    , m_before_keyword_parens(before_keyword_parens)
    , m_inside_parentheses(inside_parentheses)
    , m_inside_empty_parentheses(inside_empty_parentheses)
    , m_inside_braces(inside_braces)
    , m_inside_empty_braces(inside_empty_braces)
    , m_inside_angle_brackets(inside_angle_brackets)
    , m_inside_empty_angle_brackets(inside_empty_angle_brackets)
    , m_before_angle_brackets(before_angle_brackets)
    , m_type_modifiers(type_modifiers)
    , m_namespace_style(namespace_style)
    , m_final_newline(final_newline)
{
    validate_indent_size(m_indent_size);
}

Settings Settings::with_indent(const IndentStyle style, const std::size_t size) const
{
    validate_indent_size(size);

    Settings copy = *this;
    copy.m_indent_style = style;
    copy.m_indent_size = size;
    return copy;
}

Settings Settings::FromFile(const std::filesystem::path& path)
try
{
    return FromString(Tools::FileReader::ReadFile(path));
}
catch (...)
{
    std::throw_with_nested(std::runtime_error("Cannot load settings from file: " + path.string()));
}
