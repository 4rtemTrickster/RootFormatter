#include <gtest/gtest.h>

#include <cstddef>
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
    std::size_t expected_width;
    BraceStyle expected_brace_style = BraceStyle::Leave;
    BraceStyle expected_single_line_style = BraceStyle::Leave;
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
            , Settings::DEFAULT_INDENT_WIDTH
        },
        ValidSettingsCase{
              "DefaultsWithoutIndentSection"
            , R"(other: value
)"
            , IndentStyle::Spaces
            , Settings::DEFAULT_INDENT_WIDTH
        },
        ValidSettingsCase{
              "SpacesStyle"
            , R"(indent:
  style: spaces
  width: 2
)"
            , IndentStyle::Spaces
            , 2
        },
        ValidSettingsCase{
              "TabsStyle"
            , R"(indent:
  style: tabs
  width: 8
)"
            , IndentStyle::Tabs
            , 8
        },
        ValidSettingsCase{
              "BraceStyleAttach"
            , R"(braces:
  style: attach
)"
            , IndentStyle::Spaces
            , Settings::DEFAULT_INDENT_WIDTH
            , BraceStyle::Attach
        },
        ValidSettingsCase{
              "BraceStyleAllman"
            , R"(braces:
  style: allman
)"
            , IndentStyle::Spaces
            , Settings::DEFAULT_INDENT_WIDTH
            , BraceStyle::Allman
        },
        ValidSettingsCase{
              "BraceStyleLeaveExplicit"
            , R"(braces:
  style: leave
)"
            , IndentStyle::Spaces
            , Settings::DEFAULT_INDENT_WIDTH
            , BraceStyle::Leave
        },
        ValidSettingsCase{
              "SingleLineBraceStyleAttach"
            , R"(braces:
  single_line: attach
)"
            , IndentStyle::Spaces
            , Settings::DEFAULT_INDENT_WIDTH
            , BraceStyle::Leave
            , BraceStyle::Attach
        },
        ValidSettingsCase{
              "SingleLineBraceStyleAllman"
            , R"(braces:
  single_line: allman
)"
            , IndentStyle::Spaces
            , Settings::DEFAULT_INDENT_WIDTH
            , BraceStyle::Leave
            , BraceStyle::Allman
        },
        ValidSettingsCase{
              "AllOptionsTogether"
            , R"(indent:
  style: tabs
  width: 2
braces:
  style: allman
  single_line: attach
)"
            , IndentStyle::Tabs
            , 2
            , BraceStyle::Allman
            , BraceStyle::Attach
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
              "ZeroIndentWidth"
            , R"(indent:
  width: 0
)"
        },
        InvalidSettingsCase{
              "NegativeIndentWidth"
            , R"(indent:
  width: -1
)"
        },
        InvalidSettingsCase{
              "NonNumericIndentWidth"
            , R"(indent:
  width: abc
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
    };
}

}  // namespace

class SettingsParseTest : public ::testing::TestWithParam<ValidSettingsCase> {};

TEST_P(SettingsParseTest, ParsesDocument)
{
    const ValidSettingsCase& test_case = GetParam();
    const Settings settings = Settings::FromString(test_case.yaml);

    EXPECT_EQ(settings.indent_style(), test_case.expected_style);
    EXPECT_EQ(settings.indent_width(), test_case.expected_width);
    EXPECT_EQ(settings.brace_style(), test_case.expected_brace_style);
    EXPECT_EQ(settings.single_line_brace_style(), test_case.expected_single_line_style);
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
    EXPECT_EQ(settings.indent_width(), test_case.expected_width);
    EXPECT_EQ(settings.brace_style(), test_case.expected_brace_style);
    EXPECT_EQ(settings.single_line_brace_style(), test_case.expected_single_line_style);
}

INSTANTIATE_TEST_SUITE_P(ValidFiles, SettingsFileTest, ::testing::ValuesIn(valid_settings_cases()),
::testing::PrintToStringParamName());

//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

class SettingsInvalidTest : public ::testing::TestWithParam<InvalidSettingsCase> {};

TEST_P(SettingsInvalidTest, ThrowsOnInvalidDocument)
{
    EXPECT_THROW((void)Settings::FromString(GetParam().yaml), std::exception);
}

INSTANTIATE_TEST_SUITE_P(InvalidDocuments, SettingsInvalidTest, ::testing::ValuesIn(invalid_settings_cases()),
::testing::PrintToStringParamName());

class SettingsInvalidFileTest : public ::testing::TestWithParam<InvalidSettingsCase> {};

TEST_P(SettingsInvalidFileTest, ThrowsOnInvalidFile)
{
    const TestUtils::TempFile file(GetParam().yaml, ".yaml");

    EXPECT_THROW((void)Settings::FromFile(file.path()), std::exception);
}

INSTANTIATE_TEST_SUITE_P(InvalidFiles, SettingsInvalidFileTest, ::testing::ValuesIn(invalid_settings_cases()),
::testing::PrintToStringParamName());

//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

TEST(SettingsMissingFileTest, ThrowsOnMissingFile)
{
    EXPECT_THROW((void)Settings::FromFile("definitely_missing_settings_12345.yaml"), std::runtime_error);
}

