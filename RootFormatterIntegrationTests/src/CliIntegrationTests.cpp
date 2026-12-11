#include <gtest/gtest.h>

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <optional>
#include <string>
#include <system_error>

#include "TestPrint.h"
#include "TestUtils.h"

#ifndef ROOTFORMATTER_EXE_PATH
#define ROOTFORMATTER_EXE_PATH "RootFormatter.exe"
#endif

namespace
{

std::string quote(const std::filesystem::path& path)
{
    return "\"" + path.string() + "\"";
}

int run_root_formatter(const std::string& arguments)
{
    std::filesystem::path executable(ROOTFORMATTER_EXE_PATH);
    executable.make_preferred();

    std::string command = quote(executable) + " " + arguments;

#ifdef _WIN32
    // cmd /c снимает первую и последнюю кавычку, если кавычек в команде несколько.
    // Внешняя пара кавычек принимает это снятие на себя.
    command = "\"" + command + "\"";
#endif

    return std::system(command.c_str());
}

std::string read_all(const std::filesystem::path& path)
{
    std::ifstream in(path, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
}

}  // namespace

//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

struct FormatFileCase
{
    std::string name;
    std::string settings_yaml;
    std::string expected_output;
};

DEFINE_TEST_PARAM_PRINT_OPERATOR(FormatFileCase)

class CliIntegrationFormatTest : public ::testing::TestWithParam<FormatFileCase> {};

TEST_P(CliIntegrationFormatTest, FormatsInputFileWithSettingsIntoOutputFile)
{
    const TestUtils::TempFile input
    (
        R"(int main() {
return 0;
}
)",
        ".cpp"
    );

    const TestUtils::TempFile settings(GetParam().settings_yaml, ".yaml");

    const std::filesystem::path output = input.path().string() + ".formatted.cpp";
    std::error_code error;
    std::filesystem::remove(output, error);

    const int exit_code = run_root_formatter
    (
        "-s " + quote(settings.path())
        + " -o " + quote(output)
        + " " + quote(input.path())
    );

    EXPECT_EQ(0, exit_code);
    EXPECT_EQ(GetParam().expected_output, read_all(output));

    std::filesystem::remove(output, error);
}

INSTANTIATE_TEST_SUITE_P(Formats, CliIntegrationFormatTest, ::testing::Values
(
    FormatFileCase{
        "SpacesWidthTwo",
        R"(indent:
  style: spaces
  width: 2
)",
        R"(int main() {
  return 0;
}
)"
    },
    FormatFileCase{
        "TabsWidthFour",
        R"(indent:
  style: tabs
  width: 4
)",
        "int main() {\n\treturn 0;\n}\n"
    }
),
[](const ::testing::TestParamInfo<FormatFileCase>& info)
{
    return info.param.name;
});

//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

struct CliFailureCase
{
    std::string name;
    std::string arguments;
    bool with_input_file = false;
};

DEFINE_TEST_PARAM_PRINT_OPERATOR(CliFailureCase)

class CliIntegrationFailureTest : public ::testing::TestWithParam<CliFailureCase> {};

TEST_P(CliIntegrationFailureTest, ReturnsNonZeroExitCode)
{
    const CliFailureCase& test_case = GetParam();

    std::string arguments = test_case.arguments;

    std::optional<TestUtils::TempFile> input;
    if (test_case.with_input_file)
    {
        input.emplace("int x;\n", ".cpp");
        arguments += " " + quote(input->path());
    }

    EXPECT_NE(0, run_root_formatter(arguments + " > nul 2>&1"));
}

INSTANTIATE_TEST_SUITE_P(FailingInvocations, CliIntegrationFailureTest, ::testing::Values
(
    CliFailureCase{
        .name = "UnknownOption",
        .arguments = "--definitely-not-an-option"
    },
    CliFailureCase{
        .name = "MissingInputFile",
        .arguments = "definitely_missing_input.cpp"
    },
    CliFailureCase{
        .name = "MissingSettingsFile",
        .arguments = "-s definitely_missing_settings.yaml",
        .with_input_file = true
    }
),
[](const ::testing::TestParamInfo<CliFailureCase>& info)
{
    return info.param.name;
});

