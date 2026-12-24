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
