#pragma once

#include <cstddef>
#include <optional>

#include <gtest/gtest.h>

#include "Settings/Settings.h"

/**
 * @brief Compact construction of Settings in tests.
 * Every option defaults to the corresponding Settings default, so a test
 * names only the settings it actually cares about:
 * @code
 * TestSettings::make({.brace_style = BraceStyle::Allman})
 * @endcode
 */
namespace TestSettings
{

/// The Settings constructor arguments, in the same order, all defaulted.
struct Options
{
    IndentStyle indent_style = IndentStyle::Keep;
    std::size_t indent_size = Settings::DEFAULT_INDENT_SIZE;
    BraceStyle brace_style = BraceStyle::Keep;
    BraceStyle single_line_brace_style = BraceStyle::Keep;
    LineEndingStyle line_ending = LineEndingStyle::Keep;
    std::optional<bool> around_operators;
    std::optional<bool> after_comma;
    std::optional<bool> before_keyword_parens;
    std::optional<bool> inside_parentheses;
    std::optional<bool> inside_empty_parentheses;
    std::optional<bool> inside_braces;
    std::optional<bool> inside_empty_braces;
    std::optional<bool> inside_angle_brackets;
    std::optional<bool> inside_empty_angle_brackets;
    std::optional<bool> before_angle_brackets;
    TypeModifierSpacingSettings type_modifiers;
    NamespaceStyle namespace_style = NamespaceStyle::Keep;
    FinalNewlineStyle final_newline = FinalNewlineStyle::Keep;
    BlankLinesSettings blank_lines;
};

/**
 * @brief Builds Settings from the defaults overridden by the given options.
 * @param options Settings fields to override; omitted fields keep their default.
 * @return The constructed Settings.
 */
inline Settings make(const Options& options = {})
{
    return Settings
    (
          options.indent_style
        , options.indent_size
        , options.brace_style
        , options.single_line_brace_style
        , options.line_ending
        , options.around_operators
        , options.after_comma
        , options.before_keyword_parens
        , options.inside_parentheses
        , options.inside_empty_parentheses
        , options.inside_braces
        , options.inside_empty_braces
        , options.inside_angle_brackets
        , options.inside_empty_angle_brackets
        , options.before_angle_brackets
        , options.type_modifiers
        , options.namespace_style
        , options.final_newline
        , options.blank_lines
    );
}

/**
 * @brief The active blank-line defaults that BlankLinesSettings had before
 *        the "unspecified = don't touch" change. Unset fields of the given
 *        overrides take these values.
 * @param overrides Blank line fields to override; unset fields keep the
 *        active defaults.
 * @return Fully specified active blank line settings.
 */
inline BlankLinesSettings active_blank_lines(const BlankLinesSettings& overrides = {})
{
    return BlankLinesSettings
    {
          .keep_max_in_declarations = overrides.keep_max_in_declarations.value_or(2)
        , .keep_max_in_code = overrides.keep_max_in_code.value_or(2)
        , .remove_after_open_brace_in_declarations = overrides.remove_after_open_brace_in_declarations.value_or(true)
        , .remove_before_close_brace_in_declarations = overrides.remove_before_close_brace_in_declarations.value_or(true)
        , .remove_after_open_brace_in_code = overrides.remove_after_open_brace_in_code.value_or(true)
        , .remove_before_close_brace_in_code = overrides.remove_before_close_brace_in_code.value_or(true)
        , .count_of_blank_lines = BlankLineCounts
          {
                .around_class_struct_enum_definition       = overrides.count_of_blank_lines.around_class_struct_enum_definition.value_or(1)
              , .around_function_declarations              = overrides.count_of_blank_lines.around_function_declarations.value_or(1)
              , .around_function_definitions               = overrides.count_of_blank_lines.around_function_definitions.value_or(1)
              , .around_single_line_function_definition    = overrides.count_of_blank_lines.around_single_line_function_definition.value_or(0)
              , .around_namespaces                         = overrides.count_of_blank_lines.around_namespaces.value_or(1)
              , .around_other_definitions_and_declarations = overrides.count_of_blank_lines.around_other_definitions_and_declarations.value_or(0)
              , .before_access_specifier                   = overrides.count_of_blank_lines.before_access_specifier.value_or(1)
              , .after_access_specifier                    = overrides.count_of_blank_lines.after_access_specifier.value_or(1)
          }
    };
}

/**
 * @brief Same fields as Options, but with the active formatting defaults that
 *        Settings had before the "unspecified = don't touch" change
 *        (Spaces/4 indentation; the blank line fields are merged with the
 *        active blank-line defaults by make_active).
 *        For tests that exercise active formatting on purpose.
 */
struct ActiveOptions
{
    IndentStyle indent_style = IndentStyle::Spaces;
    std::size_t indent_size = Settings::DEFAULT_INDENT_SIZE;
    BraceStyle brace_style = BraceStyle::Keep;
    BraceStyle single_line_brace_style = BraceStyle::Keep;
    LineEndingStyle line_ending = LineEndingStyle::Keep;
    std::optional<bool> around_operators;
    std::optional<bool> after_comma;
    std::optional<bool> before_keyword_parens;
    std::optional<bool> inside_parentheses;
    std::optional<bool> inside_empty_parentheses;
    std::optional<bool> inside_braces;
    std::optional<bool> inside_empty_braces;
    std::optional<bool> inside_angle_brackets;
    std::optional<bool> inside_empty_angle_brackets;
    std::optional<bool> before_angle_brackets;
    TypeModifierSpacingSettings type_modifiers;
    NamespaceStyle namespace_style = NamespaceStyle::Keep;
    FinalNewlineStyle final_newline = FinalNewlineStyle::Keep;
    BlankLinesSettings blank_lines;
};

/**
 * @brief Builds Settings with the pre-no-op active defaults overridden by the
 *        given options.
 * @param options Fields to override; omitted fields keep the active defaults,
 *        blank line fields are merged over the active blank-line defaults.
 * @return The constructed Settings.
 */
inline Settings make_active(const ActiveOptions& options = {})
{
    return Settings
    (
          options.indent_style
        , options.indent_size
        , options.brace_style
        , options.single_line_brace_style
        , options.line_ending
        , options.around_operators
        , options.after_comma
        , options.before_keyword_parens
        , options.inside_parentheses
        , options.inside_empty_parentheses
        , options.inside_braces
        , options.inside_empty_braces
        , options.inside_angle_brackets
        , options.inside_empty_angle_brackets
        , options.before_angle_brackets
        , options.type_modifiers
        , options.namespace_style
        , options.final_newline
        , active_blank_lines(options.blank_lines)
    );
}

/**
 * @brief Compares every Settings field separately, so a failure names the field.
 * @param actual Settings produced by the code under test.
 * @param expected Settings to compare with.
 */
inline void expect_eq(const Settings& actual, const Settings& expected)
{
    EXPECT_EQ(actual.indent_style(), expected.indent_style());
    EXPECT_EQ(actual.indent_size(), expected.indent_size());
    EXPECT_EQ(actual.brace_style(), expected.brace_style());
    EXPECT_EQ(actual.single_line_brace_style(), expected.single_line_brace_style());
    EXPECT_EQ(actual.line_ending(), expected.line_ending());
    EXPECT_EQ(actual.around_operators(), expected.around_operators());
    EXPECT_EQ(actual.after_comma(), expected.after_comma());
    EXPECT_EQ(actual.before_keyword_parens(), expected.before_keyword_parens());
    EXPECT_EQ(actual.inside_parentheses(), expected.inside_parentheses());
    EXPECT_EQ(actual.inside_empty_parentheses(), expected.inside_empty_parentheses());
    EXPECT_EQ(actual.inside_braces(), expected.inside_braces());
    EXPECT_EQ(actual.inside_empty_braces(), expected.inside_empty_braces());
    EXPECT_EQ(actual.inside_angle_brackets(), expected.inside_angle_brackets());
    EXPECT_EQ(actual.inside_empty_angle_brackets(), expected.inside_empty_angle_brackets());
    EXPECT_EQ(actual.before_angle_brackets(), expected.before_angle_brackets());
    EXPECT_EQ(actual.type_modifiers(), expected.type_modifiers());
    EXPECT_EQ(actual.namespace_style(), expected.namespace_style());
    EXPECT_EQ(actual.final_newline(), expected.final_newline());
    EXPECT_EQ(actual.blank_lines(), expected.blank_lines());
}

}  // namespace TestSettings
