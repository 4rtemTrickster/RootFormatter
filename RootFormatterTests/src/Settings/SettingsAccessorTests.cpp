#include <gtest/gtest.h>

#include <optional>
#include <stdexcept>

#include "Settings/Settings.h"
#include "TestSettings.h"

TEST(SettingsConstructorTest, RejectsInvalidIndentSize)
{
    EXPECT_THROW(TestSettings::make({.indent_size = 0}), std::invalid_argument);
    EXPECT_THROW(TestSettings::make({.indent_size = Settings::MAX_INDENT_SIZE + 1}), std::invalid_argument);
}

TEST(TestSettingsFactoryTest, DefaultsMatchSettingsDefaults)
{
    // Guards the hand-written Options defaults against drift from Settings.
    TestSettings::expect_eq(TestSettings::make(), Settings{});
}

TEST(SettingsIndentTest, DefaultIsKeep)
{
    EXPECT_EQ(Settings{}.indent_style(), IndentStyle::Keep);
    EXPECT_EQ(Settings::FromString("").indent_style(), IndentStyle::Keep);
    // No Indent section at all must also mean Keep, not a parser-local default.
    EXPECT_EQ(Settings::FromString(R"(Other: Value
)").indent_style(), IndentStyle::Keep);
}

TEST(SettingsWithIndentTest, ReplacesOnlyTheIndentFields)
{
    const Settings original = TestSettings::make
    ({
          .indent_style = IndentStyle::Tabs
        , .indent_size = 2
        , .brace_style = BraceStyle::Allman
        , .around_operators = true
    });

    TestSettings::expect_eq
    (
          original.with_indent(IndentStyle::Spaces, 8)
        , TestSettings::make
          ({
                .indent_style = IndentStyle::Spaces
              , .indent_size = 8
              , .brace_style = BraceStyle::Allman
              , .around_operators = true
          })
    );
}

TEST(SettingsWithIndentTest, ValidatesTheSize)
{
    EXPECT_THROW((void)Settings{}.with_indent(IndentStyle::Spaces, 0), std::invalid_argument);
    EXPECT_THROW((void)Settings{}.with_indent(IndentStyle::Spaces, Settings::MAX_INDENT_SIZE + 1), std::invalid_argument);
}

TEST(SettingsLineEndingTest, DefaultIsKeep)
{
    EXPECT_EQ(Settings{}.line_ending(), LineEndingStyle::Keep);
    EXPECT_EQ(Settings::FromString("").line_ending(), LineEndingStyle::Keep);
}

TEST(SettingsLineEndingTest, UnknownKeyIsIgnored)
{
    EXPECT_NO_THROW((void)Settings::FromString(R"(Banana: 1
)"));
}

TEST(SettingsFinalNewlineTest, DefaultIsKeep)
{
    EXPECT_EQ(Settings{}.final_newline(), FinalNewlineStyle::Keep);
    EXPECT_EQ(Settings::FromString("").final_newline(), FinalNewlineStyle::Keep);
}

TEST(SettingsSpacingTest, DefaultsAreKeep)
{
    const Settings settings{};

    EXPECT_EQ(settings.around_operators(), std::nullopt);
    EXPECT_EQ(settings.after_comma(), std::nullopt);
    EXPECT_EQ(settings.before_keyword_parens(), std::nullopt);
    EXPECT_EQ(settings.inside_parentheses(), std::nullopt);
    EXPECT_EQ(settings.inside_empty_parentheses(), std::nullopt);
    EXPECT_EQ(settings.inside_braces(), std::nullopt);
    EXPECT_EQ(settings.inside_empty_braces(), std::nullopt);
    EXPECT_EQ(settings.inside_angle_brackets(), std::nullopt);
    EXPECT_EQ(settings.inside_empty_angle_brackets(), std::nullopt);
    EXPECT_EQ(settings.before_angle_brackets(), std::nullopt);

    const Settings parsed = Settings::FromString("");
    EXPECT_EQ(parsed.around_operators(), std::nullopt);
    EXPECT_EQ(parsed.after_comma(), std::nullopt);
    EXPECT_EQ(parsed.before_keyword_parens(), std::nullopt);
    EXPECT_EQ(parsed.inside_parentheses(), std::nullopt);
    EXPECT_EQ(parsed.inside_empty_parentheses(), std::nullopt);
    EXPECT_EQ(parsed.inside_braces(), std::nullopt);
    EXPECT_EQ(parsed.inside_empty_braces(), std::nullopt);
    EXPECT_EQ(parsed.inside_angle_brackets(), std::nullopt);
    EXPECT_EQ(parsed.inside_empty_angle_brackets(), std::nullopt);
    EXPECT_EQ(parsed.before_angle_brackets(), std::nullopt);
}

TEST(SettingsSpacingTest, ParsesExplicitTrueAndFalse)
{
    const Settings settings = Settings::FromString(R"(Spacing:
  AroundOperators: true
  AfterComma: false
  BeforeKeywordParens: true
  InsideParentheses: false
  InsideEmptyParentheses: true
  InsideBraces: true
  InsideEmptyBraces: false
  InsideAngleBrackets: true
  InsideEmptyAngleBrackets: false
  BeforeAngleBrackets: true
)");

    EXPECT_EQ(settings.around_operators(), std::optional<bool>(true));
    EXPECT_EQ(settings.after_comma(), std::optional<bool>(false));
    EXPECT_EQ(settings.before_keyword_parens(), std::optional<bool>(true));
    EXPECT_EQ(settings.inside_parentheses(), std::optional<bool>(false));
    EXPECT_EQ(settings.inside_empty_parentheses(), std::optional<bool>(true));
    EXPECT_EQ(settings.inside_braces(), std::optional<bool>(true));
    EXPECT_EQ(settings.inside_empty_braces(), std::optional<bool>(false));
    EXPECT_EQ(settings.inside_angle_brackets(), std::optional<bool>(true));
    EXPECT_EQ(settings.inside_empty_angle_brackets(), std::optional<bool>(false));
    EXPECT_EQ(settings.before_angle_brackets(), std::optional<bool>(true));
}

TEST(SettingsSpacingTest, ExplicitNullValueIsKeep)
{
    const Settings settings = Settings::FromString(R"(Spacing:
  AroundOperators:
)");

    EXPECT_EQ(settings.around_operators(), std::nullopt);
}

TEST(SettingsSpacingTest, UnknownKeyIsIgnored)
{
    EXPECT_NO_THROW((void)Settings::FromString(R"(Spacing:
  Banana: 1
)"));
}

TEST(SettingsBlankLinesTest, DefaultsAreNoop)
{
    const BlankLinesSettings defaults;

    EXPECT_EQ(defaults.keep_max_in_declarations, std::nullopt);
    EXPECT_EQ(defaults.keep_max_in_code, std::nullopt);
    EXPECT_EQ(defaults.remove_after_open_brace_in_declarations, std::nullopt);
    EXPECT_EQ(defaults.remove_before_close_brace_in_declarations, std::nullopt);
    EXPECT_EQ(defaults.remove_after_open_brace_in_code, std::nullopt);
    EXPECT_EQ(defaults.remove_before_close_brace_in_code, std::nullopt);
    EXPECT_EQ(defaults.count_of_blank_lines.around_class_struct_enum_definition, std::nullopt);
    EXPECT_EQ(defaults.count_of_blank_lines.around_function_declarations, std::nullopt);
    EXPECT_EQ(defaults.count_of_blank_lines.around_function_definitions, std::nullopt);
    EXPECT_EQ(defaults.count_of_blank_lines.around_single_line_function_definition, std::nullopt);
    EXPECT_EQ(defaults.count_of_blank_lines.around_namespaces, std::nullopt);
    EXPECT_EQ(defaults.count_of_blank_lines.around_other_definitions_and_declarations, std::nullopt);
    EXPECT_EQ(defaults.count_of_blank_lines.before_access_specifier, std::nullopt);
    EXPECT_EQ(defaults.count_of_blank_lines.after_access_specifier, std::nullopt);

    EXPECT_FALSE(defaults.count_of_blank_lines.has_value());
    EXPECT_FALSE(defaults.has_value());

    EXPECT_EQ(defaults, Settings{}.blank_lines());
    EXPECT_EQ(defaults, TestSettings::make().blank_lines());
    EXPECT_EQ(defaults, Settings::FromString("").blank_lines());
    EXPECT_EQ(defaults, Settings::FromString(R"(BlankLines:
  Banana: 1
)").blank_lines());
}

TEST(SettingsBlankLinesTest, HasValueIsTrueWhenAnyFieldSet)
{
    EXPECT_TRUE(TestSettings::make({.blank_lines = {.keep_max_in_code = 1}}).blank_lines().has_value());
    EXPECT_TRUE(TestSettings::make({.blank_lines = {.remove_after_open_brace_in_code = true}}).blank_lines().has_value());
    EXPECT_TRUE(TestSettings::make({.blank_lines = {.count_of_blank_lines = {.around_namespaces = 1}}}).blank_lines().has_value());

    // FinalNewline lives in the BlankLines section but owns only the end of
    // the file: it must not wake the blank line pass.
    EXPECT_FALSE(Settings::FromString(R"(BlankLines:
  FinalNewline: Add
)").blank_lines().has_value());
}

TEST(SettingsBlankLinesTest, RejectsCountsOutOfRange)
{
    EXPECT_THROW(TestSettings::make({.blank_lines = {.keep_max_in_code = Settings::MAX_BLANK_LINES + 1}}), std::invalid_argument);
    EXPECT_THROW
    (
        TestSettings::make({.blank_lines = {.count_of_blank_lines = {.around_namespaces = Settings::MAX_BLANK_LINES + 1}}}),
        std::invalid_argument
    );
}

TEST(SettingsBlankLinesTest, RootFinalNewlineIsIgnored)
{
    // The key lives under BlankLines now; the old place is an unknown key.
    EXPECT_EQ(FinalNewlineStyle::Keep, Settings::FromString("FinalNewline: Remove\n").final_newline());
}

TEST(SettingsTypeModifiersTest, DefaultsAreKeep)
{
    const Settings settings{};

    EXPECT_EQ(settings.type_modifiers().variables, TypeModifierSpacing::Keep);
    EXPECT_EQ(settings.type_modifiers().parameters, TypeModifierSpacing::Keep);
    EXPECT_EQ(settings.type_modifiers().return_type, TypeModifierSpacing::Keep);

    const Settings parsed = Settings::FromString("");
    EXPECT_EQ(parsed.type_modifiers().variables, TypeModifierSpacing::Keep);
    EXPECT_EQ(parsed.type_modifiers().parameters, TypeModifierSpacing::Keep);
    EXPECT_EQ(parsed.type_modifiers().return_type, TypeModifierSpacing::Keep);
}

TEST(SettingsTypeModifiersTest, ParsesStyles)
{
    const Settings settings = Settings::FromString(R"(Spacing:
  TypeModifiers:
    Variables: Left
    Parameters: Middle
    ReturnType: Right
)");

    EXPECT_EQ(settings.type_modifiers().variables, TypeModifierSpacing::Left);
    EXPECT_EQ(settings.type_modifiers().parameters, TypeModifierSpacing::Middle);
    EXPECT_EQ(settings.type_modifiers().return_type, TypeModifierSpacing::Right);
}

TEST(SettingsTypeModifiersTest, UnknownKeyIsIgnored)
{
    EXPECT_NO_THROW((void)Settings::FromString(R"(Spacing:
  TypeModifiers:
    Banana: Left
)"));
}
