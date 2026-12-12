#include <gtest/gtest.h>

#include <filesystem>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

#include "Cli/CommandLine.h"
#include "TestPrint.h"

namespace
{

struct CommandLineCase
{
    test_case_name name;
    std::vector<std::string> args;
    std::optional<std::filesystem::path> expected_settings;
    std::optional<std::filesystem::path> expected_input;
    std::optional<std::filesystem::path> expected_output;
    bool expected_help = false;
    bool expected_version = false;
};

DEFINE_TEST_PARAM_PRINT_OPERATOR(CommandLineCase)

}  // namespace

class CommandLineParseTest : public ::testing::TestWithParam<CommandLineCase>
{
protected:
    static void expect_options_match(const CommandLineOptions& options, const CommandLineCase& test_case)
    {
        EXPECT_EQ(options.settings_path, test_case.expected_settings);
        EXPECT_EQ(options.input_path, test_case.expected_input);
        EXPECT_EQ(options.output_path, test_case.expected_output);
        EXPECT_EQ(options.help, test_case.expected_help);
        EXPECT_EQ(options.version, test_case.expected_version);
    }
};

TEST_P(CommandLineParseTest, ParsesArguments)
{
    expect_options_match(CommandLine::Parse(GetParam().args), GetParam());
}

TEST_P(CommandLineParseTest, ParsesArgcArgv)
{
    std::vector<const char*> argv{"RootFormatter"};
    for (const std::string& arg : GetParam().args)
    {
        argv.push_back(arg.c_str());
    }

    const CommandLineOptions options = CommandLine::Parse(static_cast<int>(argv.size()), argv.data());

    expect_options_match(options, GetParam());
}

INSTANTIATE_TEST_SUITE_P(Arguments, CommandLineParseTest, ::testing::Values
(
    CommandLineCase{
        .name = test_case_name("LongSettings"),
        .args = {"--settings", "config.yaml", "input.cpp"},
        .expected_settings = "config.yaml",
        .expected_input = "input.cpp"
    },
    CommandLineCase{
        .name = test_case_name("ShortSettings"),
        .args = {"-s", "config.yaml", "input.cpp"},
        .expected_settings = "config.yaml",
        .expected_input = "input.cpp"
    },
    CommandLineCase{
        .name = test_case_name("Output"),
        .args = {"-o", "out.cpp", "input.cpp"},
        .expected_input = "input.cpp",
        .expected_output = "out.cpp"
    },
    CommandLineCase{
        .name = test_case_name("LongHelp"),
        .args = {"--help"},
        .expected_help = true
    },
    CommandLineCase{
        .name = test_case_name("ShortHelp"),
        .args = {"-h"},
        .expected_help = true
    },
    CommandLineCase{
        .name = test_case_name("LongVersion"),
        .args = {"--version"},
        .expected_version = true
    },
    CommandLineCase{
        .name = test_case_name("ShortVersion"),
        .args = {"-v"},
        .expected_version = true
    }
),
::testing::PrintToStringParamName());

//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

struct InvalidCommandLineCase
{
    test_case_name name;
    std::vector<std::string> args;
};

DEFINE_TEST_PARAM_PRINT_OPERATOR(InvalidCommandLineCase)

class CommandLineInvalidTest : public ::testing::TestWithParam<InvalidCommandLineCase> {};

TEST_P(CommandLineInvalidTest, Throws)
{
    EXPECT_THROW((void)CommandLine::Parse(GetParam().args), std::runtime_error);
}

INSTANTIATE_TEST_SUITE_P(InvalidArguments, CommandLineInvalidTest, ::testing::Values
(
      InvalidCommandLineCase{.name = test_case_name("MissingSettingsValue"), .args = {"--settings"}}
    , InvalidCommandLineCase{.name = test_case_name("UnknownOption"), .args = {"--nonsense"}}
),
::testing::PrintToStringParamName());

//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

struct HelpOptionCase
{
    test_case_name name;
    std::string option;
};

DEFINE_TEST_PARAM_PRINT_OPERATOR(HelpOptionCase)

class CommandLineHelpTextTest : public ::testing::TestWithParam<HelpOptionCase> {};

TEST_P(CommandLineHelpTextTest, MentionsOption)
{
    EXPECT_NE(CommandLine::HelpText().find(GetParam().option), std::string::npos);
}

INSTANTIATE_TEST_SUITE_P(Options, CommandLineHelpTextTest, ::testing::Values
(
      HelpOptionCase{test_case_name("Settings"), "--settings"}
    , HelpOptionCase{test_case_name("Output"),   "--output"}
    , HelpOptionCase{test_case_name("Help"),     "--help"}
    , HelpOptionCase{test_case_name("Version"),  "--version"}
    , HelpOptionCase{test_case_name("Input"),    "--input"}
),
::testing::PrintToStringParamName());

