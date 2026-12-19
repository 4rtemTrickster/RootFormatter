#include <gtest/gtest.h>

#include <cstddef>
#include <filesystem>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

#include "Settings/Settings.h"
#include "TestPrint.h"
#include "TestUtils.h"

namespace
{

struct ValidSettingsCase
{
    test_case_name name;
    std::string yaml;
    IndentStyle expected_style;
    std::size_t expected_size;
    BraceStyle expected_brace_style = BraceStyle::Leave;
    BraceStyle expected_single_line_style = BraceStyle::Leave;
    LineEndingStyle expected_line_ending = LineEndingStyle::Keep;
    std::optional<bool> expected_around_operators = std::nullopt;
    std::optional<bool> expected_after_comma = std::nullopt;
    std::optional<bool> expected_before_keyword_parens = std::nullopt;
    std::optional<bool> expected_inside_parentheses = std::nullopt;
    std::optional<bool> expected_inside_empty_parentheses = std::nullopt;
    NamespaceStyle expected_namespace_style = NamespaceStyle::Leave;
    FinalNewlineStyle expected_final_newline = FinalNewlineStyle::Keep;
};

DEFINE_TEST_PARAM_PRINT_OPERATOR(ValidSettingsCase)

std::vector<ValidSettingsCase> valid_settings_cases()
{
    return
    {
        ValidSettingsCase{
              "DefaultsOnEmptyDocument"
            , ""
            , IndentStyle::Spaces
            , Settings::DEFAULT_INDENT_SIZE
        },
        ValidSettingsCase{
              "DefaultsWithoutIndentSection"
            , R"(Other: Value
)"
            , IndentStyle::Spaces
            , Settings::DEFAULT_INDENT_SIZE
        },
        ValidSettingsCase{
              "SpacesStyle"
            , R"(Indent:
  Style: Spaces
  Size: 2
)"
            , IndentStyle::Spaces
            , 2
        },
        ValidSettingsCase{
              "TabsStyle"
            , R"(Indent:
  Style: Tabs
  Size: 8
)"
            , IndentStyle::Tabs
            , 8
        },
        ValidSettingsCase{
              "KeepStyle"
            , R"(Indent:
  Style: Keep
)"
            , IndentStyle::Keep
            , Settings::DEFAULT_INDENT_SIZE
        },
        ValidSettingsCase{
              "NormalizeStyle"
            , R"(Indent:
  Style: Normalize
)"
            , IndentStyle::Normalize
            , Settings::DEFAULT_INDENT_SIZE
        },
        ValidSettingsCase{
              "BraceStyleAttach"
            , R"(Braces:
  Style: Attach
)"
            , IndentStyle::Spaces
            , Settings::DEFAULT_INDENT_SIZE
            , BraceStyle::Attach
        },
        ValidSettingsCase{
              "BraceStyleAllman"
            , R"(Braces:
  Style: Allman
)"
            , IndentStyle::Spaces
            , Settings::DEFAULT_INDENT_SIZE
            , BraceStyle::Allman
        },
        ValidSettingsCase{
              "BraceStyleLeaveExplicit"
            , R"(Braces:
  Style: Leave
)"
            , IndentStyle::Spaces
            , Settings::DEFAULT_INDENT_SIZE
            , BraceStyle::Leave
        },
        ValidSettingsCase{
              "SingleLineBraceStyleAttach"
            , R"(Braces:
  SingleLine: Attach
)"
            , IndentStyle::Spaces
            , Settings::DEFAULT_INDENT_SIZE
            , BraceStyle::Leave
            , BraceStyle::Attach
        },
        ValidSettingsCase{
              "SingleLineBraceStyleAllman"
            , R"(Braces:
  SingleLine: Allman
)"
            , IndentStyle::Spaces
            , Settings::DEFAULT_INDENT_SIZE
            , BraceStyle::Leave
            , BraceStyle::Allman
        },
        ValidSettingsCase{
              "AllOptionsTogether"
            , R"(Indent:
  Style: Tabs
  Size: 2
Braces:
  Style: Allman
  SingleLine: Attach
LineEndings: Crlf
FinalNewline: Remove
Spacing:
  AroundOperators: true
  AfterComma: false
  BeforeKeywordParens: true
  InsideParentheses: false
  InsideEmptyParentheses: true
)"
            , IndentStyle::Tabs
            , 2
            , BraceStyle::Allman
            , BraceStyle::Attach
            , LineEndingStyle::Crlf
            , true
            , false
            , true
            , false
            , true
            , NamespaceStyle::Leave
            , FinalNewlineStyle::Remove
        },
        ValidSettingsCase{
              "InsideParenthesesTrue"
            , R"(Spacing:
  InsideParentheses: true
)"
            , IndentStyle::Spaces
            , Settings::DEFAULT_INDENT_SIZE
            , BraceStyle::Leave
            , BraceStyle::Leave
            , LineEndingStyle::Keep
            , std::nullopt
            , std::nullopt
            , std::nullopt
            , true
        },
        ValidSettingsCase{
              "InsideEmptyParenthesesFalse"
            , R"(Spacing:
  InsideEmptyParentheses: false
)"
            , IndentStyle::Spaces
            , Settings::DEFAULT_INDENT_SIZE
            , BraceStyle::Leave
            , BraceStyle::Leave
            , LineEndingStyle::Keep
            , std::nullopt
            , std::nullopt
            , std::nullopt
            , std::nullopt
            , false
        },
        ValidSettingsCase{
              "MaxIndentSizeAccepted"
            , R"(Indent:
  Size: 16
)"
            , IndentStyle::Spaces
            , Settings::MAX_INDENT_SIZE
        },
        ValidSettingsCase{
              "UnknownKeysAreIgnored"
            , R"(Indent:
  Banana: 1
)"
            , IndentStyle::Spaces
            , Settings::DEFAULT_INDENT_SIZE
        },
        ValidSettingsCase{
              "NullRootUsesDefaults"
            , R"(~
)"
            , IndentStyle::Spaces
            , Settings::DEFAULT_INDENT_SIZE
        },
        ValidSettingsCase{
              "LineEndingsLf"
            , R"(LineEndings: Lf
)"
            , IndentStyle::Spaces
            , Settings::DEFAULT_INDENT_SIZE
            , BraceStyle::Leave
            , BraceStyle::Leave
            , LineEndingStyle::Lf
        },
        ValidSettingsCase{
              "LineEndingsCrlf"
            , R"(LineEndings: Crlf
)"
            , IndentStyle::Spaces
            , Settings::DEFAULT_INDENT_SIZE
            , BraceStyle::Leave
            , BraceStyle::Leave
            , LineEndingStyle::Crlf
        },
        ValidSettingsCase{
              "LineEndingsKeep"
            , R"(LineEndings: Keep
)"
            , IndentStyle::Spaces
            , Settings::DEFAULT_INDENT_SIZE
            , BraceStyle::Leave
            , BraceStyle::Leave
            , LineEndingStyle::Keep
        },
        ValidSettingsCase{
              "LineEndingsNormalize"
            , R"(LineEndings: Normalize
)"
            , IndentStyle::Spaces
            , Settings::DEFAULT_INDENT_SIZE
            , BraceStyle::Leave
            , BraceStyle::Leave
            , LineEndingStyle::Normalize
        },
        ValidSettingsCase{
              "NamespaceIndentLeaveStyle"
            , R"(Indent:
  NamespaceIndent: Leave
)"
            , IndentStyle::Spaces
            , Settings::DEFAULT_INDENT_SIZE
            , BraceStyle::Leave
            , BraceStyle::Leave
            , LineEndingStyle::Keep
            , std::nullopt
            , std::nullopt
            , std::nullopt
            , std::nullopt
            , std::nullopt
            , NamespaceStyle::Leave
        },
        ValidSettingsCase{
              "NamespaceIndentIndentStyle"
            , R"(Indent:
  NamespaceIndent: Indent
)"
            , IndentStyle::Spaces
            , Settings::DEFAULT_INDENT_SIZE
            , BraceStyle::Leave
            , BraceStyle::Leave
            , LineEndingStyle::Keep
            , std::nullopt
            , std::nullopt
            , std::nullopt
            , std::nullopt
            , std::nullopt
            , NamespaceStyle::Indent
        },
        ValidSettingsCase{
              "NamespaceIndentNoIndentStyle"
            , R"(Indent:
  NamespaceIndent: NoIndent
)"
            , IndentStyle::Spaces
            , Settings::DEFAULT_INDENT_SIZE
            , BraceStyle::Leave
            , BraceStyle::Leave
            , LineEndingStyle::Keep
            , std::nullopt
            , std::nullopt
            , std::nullopt
            , std::nullopt
            , std::nullopt
            , NamespaceStyle::NoIndent
        },
        ValidSettingsCase{
              "FinalNewlineAdd"
            , R"(FinalNewline: Add
)"
            , IndentStyle::Spaces
            , Settings::DEFAULT_INDENT_SIZE
            , BraceStyle::Leave
            , BraceStyle::Leave
            , LineEndingStyle::Keep
            , std::nullopt
            , std::nullopt
            , std::nullopt
            , std::nullopt
            , std::nullopt
            , NamespaceStyle::Leave
            , FinalNewlineStyle::Add
        },
        ValidSettingsCase{
              "FinalNewlineRemove"
            , R"(FinalNewline: Remove
)"
            , IndentStyle::Spaces
            , Settings::DEFAULT_INDENT_SIZE
            , BraceStyle::Leave
            , BraceStyle::Leave
            , LineEndingStyle::Keep
            , std::nullopt
            , std::nullopt
            , std::nullopt
            , std::nullopt
            , std::nullopt
            , NamespaceStyle::Leave
            , FinalNewlineStyle::Remove
        },
        ValidSettingsCase{
              "FinalNewlineKeep"
            , R"(FinalNewline: Keep
)"
            , IndentStyle::Spaces
            , Settings::DEFAULT_INDENT_SIZE
            , BraceStyle::Leave
            , BraceStyle::Leave
            , LineEndingStyle::Keep
            , std::nullopt
            , std::nullopt
            , std::nullopt
            , std::nullopt
            , std::nullopt
            , NamespaceStyle::Leave
            , FinalNewlineStyle::Keep
        },
        ValidSettingsCase{
              "NamespaceIndentUnknownKeyIgnored"
            , R"(Indent:
  NamespaceIndent: Leave
  Banana: 1
)"
            , IndentStyle::Spaces
            , Settings::DEFAULT_INDENT_SIZE
            , BraceStyle::Leave
            , BraceStyle::Leave
            , LineEndingStyle::Keep
            , std::nullopt
            , std::nullopt
            , std::nullopt
            , std::nullopt
            , std::nullopt
            , NamespaceStyle::Leave
        },
    };
}

struct InvalidSettingsCase
{
    test_case_name name;
    std::string yaml;
};

DEFINE_TEST_PARAM_PRINT_OPERATOR(InvalidSettingsCase)

std::vector<InvalidSettingsCase> invalid_settings_cases()
{
    return
    {
        InvalidSettingsCase{
              "UnknownIndentStyle"
            , R"(Indent:
  Style: Bananas
)"
        },
        InvalidSettingsCase{
              "RenamedIndentWidthKey"
            , R"(Indent:
  Width: 2
)"
        },
        InvalidSettingsCase{
              "NonMappingDocument"
            , R"(- a
- b
)"
        },
        InvalidSettingsCase{
              "NonMappingIndentSection"
            , R"(Indent: 4
)"
        },
        InvalidSettingsCase{
              "ZeroIndentSize"
            , R"(Indent:
  Size: 0
)"
        },
        InvalidSettingsCase{
              "ZeroIndentSizeWithKeep"
            , R"(Indent:
  Style: Keep
  Size: 0
)"
        },
        InvalidSettingsCase{
              "NegativeIndentSize"
            , R"(Indent:
  Size: -1
)"
        },
        InvalidSettingsCase{
              "NonNumericIndentSize"
            , R"(Indent:
  Size: abc
)"
        },
        InvalidSettingsCase{
              "IndentSizeTooLarge"
            , R"(Indent:
  Size: 17
)"
        },
        InvalidSettingsCase{
              "MalformedYamlSyntax"
            , R"(Indent: [unclosed
)"
        },
        InvalidSettingsCase{
              "UnknownBraceStyle"
            , R"(Braces:
  Style: Bananas
)"
        },
        InvalidSettingsCase{
              "UnknownSingleLineBraceStyle"
            , R"(Braces:
  SingleLine: Bananas
)"
        },
        InvalidSettingsCase{
              "NonMappingBracesSection"
            , R"(Braces: 4
)"
        },
        InvalidSettingsCase{
              "UnknownLineEndingStyle"
            , R"(LineEndings: Bananas
)"
        },
        InvalidSettingsCase{
              "NonStringLineEndingStyle"
            , R"(LineEndings: 4
)"
        },
        InvalidSettingsCase{
              "UnknownFinalNewlineStyle"
            , R"(FinalNewline: Bananas
)"
        },
        InvalidSettingsCase{
              "NonStringFinalNewlineStyle"
            , R"(FinalNewline: 4
)"
        },
        InvalidSettingsCase{
              "NonMappingSpacingSection"
            , R"(Spacing: 4
)"
        },
        InvalidSettingsCase{
              "NonBoolSpacingValue"
            , R"(Spacing:
  AroundOperators: Banana
)"
        },
        InvalidSettingsCase{
              "UnknownNamespaceStyle"
            , R"(Indent:
  NamespaceIndent: Bananas
)"
        },
        InvalidSettingsCase{
              "NonScalarNamespaceStyle"
            , R"(Indent:
  NamespaceIndent: [1]
)"
        },
        InvalidSettingsCase{
              "LowercaseSectionName"
            , R"(indent:
  style: spaces
  size: 2
)"
        },
        InvalidSettingsCase{
              "LowercaseNestedKey"
            , R"(Indent:
  style: Spaces
)"
        },
        InvalidSettingsCase{
              "LowercaseRenamedWidthKey"
            , R"(Indent:
  width: 2
)"
        },
    };
}

}  // namespace

class SettingsParseTest : public ::testing::TestWithParam<ValidSettingsCase> {};

TEST_P(SettingsParseTest, ParsesDocument)
{
    const ValidSettingsCase& test_case = GetParam();
    const Settings settings = Settings::FromString(test_case.yaml);

    EXPECT_EQ(settings.indent_style(), test_case.expected_style);
    EXPECT_EQ(settings.indent_size(), test_case.expected_size);
    EXPECT_EQ(settings.brace_style(), test_case.expected_brace_style);
    EXPECT_EQ(settings.single_line_brace_style(), test_case.expected_single_line_style);
    EXPECT_EQ(settings.line_ending(), test_case.expected_line_ending);
    EXPECT_EQ(settings.around_operators(), test_case.expected_around_operators);
    EXPECT_EQ(settings.after_comma(), test_case.expected_after_comma);
    EXPECT_EQ(settings.before_keyword_parens(), test_case.expected_before_keyword_parens);
    EXPECT_EQ(settings.inside_parentheses(), test_case.expected_inside_parentheses);
    EXPECT_EQ(settings.inside_empty_parentheses(), test_case.expected_inside_empty_parentheses);
    EXPECT_EQ(settings.namespace_style(), test_case.expected_namespace_style);
    EXPECT_EQ(settings.final_newline(), test_case.expected_final_newline);
}

INSTANTIATE_TEST_SUITE_P(ValidDocuments, SettingsParseTest, ::testing::ValuesIn(valid_settings_cases()),
::testing::PrintToStringParamName());

class SettingsFileTest : public ::testing::TestWithParam<ValidSettingsCase> {};

TEST_P(SettingsFileTest, ReadsAndParsesFile)
{
    const ValidSettingsCase& test_case = GetParam();
    const TestUtils::TempFile file(test_case.yaml, ".yaml");

    const Settings settings = Settings::FromFile(file.path());

    EXPECT_EQ(settings.indent_style(), test_case.expected_style);
    EXPECT_EQ(settings.indent_size(), test_case.expected_size);
    EXPECT_EQ(settings.brace_style(), test_case.expected_brace_style);
    EXPECT_EQ(settings.single_line_brace_style(), test_case.expected_single_line_style);
    EXPECT_EQ(settings.line_ending(), test_case.expected_line_ending);
    EXPECT_EQ(settings.around_operators(), test_case.expected_around_operators);
    EXPECT_EQ(settings.after_comma(), test_case.expected_after_comma);
    EXPECT_EQ(settings.before_keyword_parens(), test_case.expected_before_keyword_parens);
    EXPECT_EQ(settings.inside_parentheses(), test_case.expected_inside_parentheses);
    EXPECT_EQ(settings.inside_empty_parentheses(), test_case.expected_inside_empty_parentheses);
    EXPECT_EQ(settings.namespace_style(), test_case.expected_namespace_style);
    EXPECT_EQ(settings.final_newline(), test_case.expected_final_newline);
}

INSTANTIATE_TEST_SUITE_P(ValidFiles, SettingsFileTest, ::testing::ValuesIn(valid_settings_cases()),
::testing::PrintToStringParamName());

//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

class SettingsInvalidTest : public ::testing::TestWithParam<InvalidSettingsCase> {};

TEST_P(SettingsInvalidTest, ThrowsOnInvalidDocument)
{
    EXPECT_THROW((void)Settings::FromString(GetParam().yaml), std::runtime_error);
}

INSTANTIATE_TEST_SUITE_P(InvalidDocuments, SettingsInvalidTest, ::testing::ValuesIn(invalid_settings_cases()),
::testing::PrintToStringParamName());

class SettingsInvalidFileTest : public ::testing::TestWithParam<InvalidSettingsCase> {};

TEST_P(SettingsInvalidFileTest, ThrowsOnInvalidFile)
{
    const TestUtils::TempFile file(GetParam().yaml, ".yaml");

    EXPECT_THROW((void)Settings::FromFile(file.path()), std::runtime_error);
}

INSTANTIATE_TEST_SUITE_P(InvalidFiles, SettingsInvalidFileTest, ::testing::ValuesIn(invalid_settings_cases()),
::testing::PrintToStringParamName());

//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

TEST(SettingsMissingFileTest, ThrowsOnMissingFile)
{
    EXPECT_THROW((void)Settings::FromFile("definitely_missing_settings_12345.yaml"), std::runtime_error);
}

TEST(SettingsConstructorTest, RejectsInvalidIndentSize)
{
    EXPECT_THROW(Settings(IndentStyle::Spaces, 0), std::invalid_argument);
    EXPECT_THROW(Settings(IndentStyle::Spaces, Settings::MAX_INDENT_SIZE + 1), std::invalid_argument);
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

    const Settings parsed = Settings::FromString("");
    EXPECT_EQ(parsed.around_operators(), std::nullopt);
    EXPECT_EQ(parsed.after_comma(), std::nullopt);
    EXPECT_EQ(parsed.before_keyword_parens(), std::nullopt);
    EXPECT_EQ(parsed.inside_parentheses(), std::nullopt);
    EXPECT_EQ(parsed.inside_empty_parentheses(), std::nullopt);
}

TEST(SettingsSpacingTest, ParsesExplicitTrueAndFalse)
{
    const Settings settings = Settings::FromString(R"(Spacing:
  AroundOperators: true
  AfterComma: false
  BeforeKeywordParens: true
  InsideParentheses: false
  InsideEmptyParentheses: true
)");

    EXPECT_EQ(settings.around_operators(), std::optional<bool>(true));
    EXPECT_EQ(settings.after_comma(), std::optional<bool>(false));
    EXPECT_EQ(settings.before_keyword_parens(), std::optional<bool>(true));
    EXPECT_EQ(settings.inside_parentheses(), std::optional<bool>(false));
    EXPECT_EQ(settings.inside_empty_parentheses(), std::optional<bool>(true));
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

//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

TEST(SettingsExampleConfigTest, ShippedExampleConfigParses)
{
    // The example config must stay valid for the parser: drift between
    // the documentation and the settings schema would otherwise go unnoticed.
    const Settings settings = Settings::FromFile(std::filesystem::path(ROOTFORMATTER_SOURCE_DIR) / "config" / "format.example.yaml");

    EXPECT_EQ(settings.indent_style(), IndentStyle::Spaces);
    EXPECT_EQ(settings.indent_size(), 4);
    EXPECT_EQ(settings.brace_style(), BraceStyle::Attach);
    EXPECT_EQ(settings.single_line_brace_style(), BraceStyle::Leave);
    EXPECT_EQ(settings.line_ending(), LineEndingStyle::Keep);
    EXPECT_EQ(settings.around_operators(), std::optional<bool>(true));
    EXPECT_EQ(settings.after_comma(), std::optional<bool>(true));
    EXPECT_EQ(settings.before_keyword_parens(), std::optional<bool>(true));
    EXPECT_EQ(settings.inside_parentheses(), std::optional<bool>(true));
    EXPECT_EQ(settings.inside_empty_parentheses(), std::optional<bool>(false));
    EXPECT_EQ(settings.namespace_style(), NamespaceStyle::Leave);
    EXPECT_EQ(settings.final_newline(), FinalNewlineStyle::Keep);
}
