#include <gtest/gtest.h>

#include <cstddef>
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
    NamespaceStyle expected_namespace_style = NamespaceStyle::Leave;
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
            , R"(other: value
)"
            , IndentStyle::Spaces
            , Settings::DEFAULT_INDENT_SIZE
        },
        ValidSettingsCase{
              "SpacesStyle"
            , R"(indent:
  style: spaces
  size: 2
)"
            , IndentStyle::Spaces
            , 2
        },
        ValidSettingsCase{
              "TabsStyle"
            , R"(indent:
  style: tabs
  size: 8
)"
            , IndentStyle::Tabs
            , 8
        },
        ValidSettingsCase{
              "KeepStyle"
            , R"(indent:
  style: keep
)"
            , IndentStyle::Keep
            , Settings::DEFAULT_INDENT_SIZE
        },
        ValidSettingsCase{
              "NormalizeStyle"
            , R"(indent:
  style: normalize
)"
            , IndentStyle::Normalize
            , Settings::DEFAULT_INDENT_SIZE
        },
        ValidSettingsCase{
              "BraceStyleAttach"
            , R"(braces:
  style: attach
)"
            , IndentStyle::Spaces
            , Settings::DEFAULT_INDENT_SIZE
            , BraceStyle::Attach
        },
        ValidSettingsCase{
              "BraceStyleAllman"
            , R"(braces:
  style: allman
)"
            , IndentStyle::Spaces
            , Settings::DEFAULT_INDENT_SIZE
            , BraceStyle::Allman
        },
        ValidSettingsCase{
              "BraceStyleLeaveExplicit"
            , R"(braces:
  style: leave
)"
            , IndentStyle::Spaces
            , Settings::DEFAULT_INDENT_SIZE
            , BraceStyle::Leave
        },
        ValidSettingsCase{
              "SingleLineBraceStyleAttach"
            , R"(braces:
  single_line: attach
)"
            , IndentStyle::Spaces
            , Settings::DEFAULT_INDENT_SIZE
            , BraceStyle::Leave
            , BraceStyle::Attach
        },
        ValidSettingsCase{
              "SingleLineBraceStyleAllman"
            , R"(braces:
  single_line: allman
)"
            , IndentStyle::Spaces
            , Settings::DEFAULT_INDENT_SIZE
            , BraceStyle::Leave
            , BraceStyle::Allman
        },
        ValidSettingsCase{
              "AllOptionsTogether"
            , R"(indent:
  style: tabs
  size: 2
braces:
  style: allman
  single_line: attach
line_endings:
  style: crlf
spacing:
  around_operators: true
  after_comma: false
  before_keyword_parens: true
)"
            , IndentStyle::Tabs
            , 2
            , BraceStyle::Allman
            , BraceStyle::Attach
            , LineEndingStyle::Crlf
            , true
            , false
            , true
        },
        ValidSettingsCase{
              "MaxIndentSizeAccepted"
            , R"(indent:
  size: 16
)"
            , IndentStyle::Spaces
            , Settings::MAX_INDENT_SIZE
        },
        ValidSettingsCase{
              "UnknownKeysAreIgnored"
            , R"(indent:
  banana: 1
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
            , R"(line_endings:
  style: lf
)"
            , IndentStyle::Spaces
            , Settings::DEFAULT_INDENT_SIZE
            , BraceStyle::Leave
            , BraceStyle::Leave
            , LineEndingStyle::Lf
        },
        ValidSettingsCase{
              "LineEndingsCrlf"
            , R"(line_endings:
  style: crlf
)"
            , IndentStyle::Spaces
            , Settings::DEFAULT_INDENT_SIZE
            , BraceStyle::Leave
            , BraceStyle::Leave
            , LineEndingStyle::Crlf
        },
        ValidSettingsCase{
              "LineEndingsKeep"
            , R"(line_endings:
  style: keep
)"
            , IndentStyle::Spaces
            , Settings::DEFAULT_INDENT_SIZE
            , BraceStyle::Leave
            , BraceStyle::Leave
            , LineEndingStyle::Keep
        },
        ValidSettingsCase{
              "LineEndingsNormalize"
            , R"(line_endings:
  style: normalize
)"
            , IndentStyle::Spaces
            , Settings::DEFAULT_INDENT_SIZE
            , BraceStyle::Leave
            , BraceStyle::Leave
            , LineEndingStyle::Normalize
        },
        ValidSettingsCase{
              "NamespaceLeaveStyle"
            , R"(namespace:
  style: leave
)"
            , IndentStyle::Spaces
            , Settings::DEFAULT_INDENT_SIZE
            , BraceStyle::Leave
            , BraceStyle::Leave
            , LineEndingStyle::Keep
            , std::nullopt
            , std::nullopt
            , std::nullopt
            , NamespaceStyle::Leave
        },
        ValidSettingsCase{
              "NamespaceIndentStyle"
            , R"(namespace:
  style: indent
)"
            , IndentStyle::Spaces
            , Settings::DEFAULT_INDENT_SIZE
            , BraceStyle::Leave
            , BraceStyle::Leave
            , LineEndingStyle::Keep
            , std::nullopt
            , std::nullopt
            , std::nullopt
            , NamespaceStyle::Indent
        },
        ValidSettingsCase{
              "NamespaceNoIndentStyle"
            , R"(namespace:
  style: no-indent
)"
            , IndentStyle::Spaces
            , Settings::DEFAULT_INDENT_SIZE
            , BraceStyle::Leave
            , BraceStyle::Leave
            , LineEndingStyle::Keep
            , std::nullopt
            , std::nullopt
            , std::nullopt
            , NamespaceStyle::NoIndent
        },
        ValidSettingsCase{
              "NamespaceUnknownKeyIgnored"
            , R"(namespace:
  banana: 1
)"
            , IndentStyle::Spaces
            , Settings::DEFAULT_INDENT_SIZE
            , BraceStyle::Leave
            , BraceStyle::Leave
            , LineEndingStyle::Keep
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
            , R"(indent:
  style: bananas
)"
        },
        InvalidSettingsCase{
              "RenamedIndentWidthKey"
            , R"(indent:
  width: 2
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
            , R"(indent: 4
)"},
        InvalidSettingsCase{
              "ZeroIndentSize"
            , R"(indent:
  size: 0
)"
        },
        InvalidSettingsCase{
              "ZeroIndentSizeWithKeep"
            , R"(indent:
  style: keep
  size: 0
)"
        },
        InvalidSettingsCase{
              "NegativeIndentSize"
            , R"(indent:
  size: -1
)"
        },
        InvalidSettingsCase{
              "NonNumericIndentSize"
            , R"(indent:
  size: abc
)"},
        InvalidSettingsCase{
              "IndentSizeTooLarge"
            , R"(indent:
  size: 100
)"},
        InvalidSettingsCase{
              "UnknownBraceStyle"
            , R"(braces:
  style: bananas
)"
        },
        InvalidSettingsCase{
              "UnknownSingleLineBraceStyle"
            , R"(braces:
  single_line: bananas
)"
        },
        InvalidSettingsCase{
              "NonMappingBracesSection"
            , R"(braces: 4
)"
        },
        InvalidSettingsCase{
              "IndentSizeAboveMax"
            , R"(indent:
  size: 17
)"
        },
        InvalidSettingsCase{
              "MalformedYamlSyntax"
            , R"(indent: [unclosed
)"
        },
        InvalidSettingsCase{
              "UnknownLineEndingStyle"
            , R"(line_endings:
  style: bananas
)"
        },
        InvalidSettingsCase{
              "NonMappingLineEndingsSection"
            , R"(line_endings: 4
)"
        },
        InvalidSettingsCase{
              "NonScalarLineEndingStyle"
            , R"(line_endings:
  style: [1]
)"
        },
        InvalidSettingsCase{
              "NonMappingSpacingSection"
            , R"(spacing: 4
)"
        },
        InvalidSettingsCase{
              "NonBoolSpacingValue"
            , R"(spacing:
  around_operators: banana
)"
        },
        InvalidSettingsCase{
              "NonMappingNamespaceSection"
            , R"(namespace: 4
)"
        },
        InvalidSettingsCase{
              "UnknownNamespaceStyle"
            , R"(namespace:
  style: bananas
)"
        },
        InvalidSettingsCase{
              "NonScalarNamespaceStyle"
            , R"(namespace:
  style: [1]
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
    EXPECT_EQ(settings.namespace_style(), test_case.expected_namespace_style);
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
    EXPECT_EQ(settings.namespace_style(), test_case.expected_namespace_style);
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
    EXPECT_NO_THROW((void)Settings::FromString(R"(line_endings:
  banana: 1
)"));
}

TEST(SettingsSpacingTest, DefaultsAreKeep)
{
    const Settings settings{};

    EXPECT_EQ(settings.around_operators(), std::nullopt);
    EXPECT_EQ(settings.after_comma(), std::nullopt);
    EXPECT_EQ(settings.before_keyword_parens(), std::nullopt);

    const Settings parsed = Settings::FromString("");
    EXPECT_EQ(parsed.around_operators(), std::nullopt);
    EXPECT_EQ(parsed.after_comma(), std::nullopt);
    EXPECT_EQ(parsed.before_keyword_parens(), std::nullopt);
}

TEST(SettingsSpacingTest, ParsesExplicitTrueAndFalse)
{
    const Settings settings = Settings::FromString(R"(spacing:
  around_operators: true
  after_comma: false
  before_keyword_parens: true
)");

    EXPECT_EQ(settings.around_operators(), std::optional<bool>(true));
    EXPECT_EQ(settings.after_comma(), std::optional<bool>(false));
    EXPECT_EQ(settings.before_keyword_parens(), std::optional<bool>(true));
}

TEST(SettingsSpacingTest, ExplicitNullValueIsKeep)
{
    const Settings settings = Settings::FromString(R"(spacing:
  around_operators:
)");

    EXPECT_EQ(settings.around_operators(), std::nullopt);
}

TEST(SettingsSpacingTest, UnknownKeyIsIgnored)
{
    EXPECT_NO_THROW((void)Settings::FromString(R"(spacing:
  banana: 1
)"));
}

