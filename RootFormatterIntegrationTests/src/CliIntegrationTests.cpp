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

/// База интеграционных тестов CLI: общие хелперы запуска RootFormatter.
template <typename Param>
class CliIntegrationTest : public ::testing::TestWithParam<Param>
{
protected:
    static std::string quote(const std::filesystem::path& path)
    {
        return "\"" + path.string() + "\"";
    }

    static int run_root_formatter(const std::string& arguments)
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

    static std::string read_all(const std::filesystem::path& path)
    {
        std::ifstream in(path, std::ios::binary);
        return std::string(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
    }
};

}  // namespace

//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

struct FormatFileCase
{
    test_case_name name;
    std::string settings_yaml;
    std::string expected_output;
    std::string input = "int main() {\nreturn 0;\n}\n";
};

DEFINE_TEST_PARAM_PRINT_OPERATOR(FormatFileCase)

class CliIntegrationFormatTest : public CliIntegrationTest<FormatFileCase> {};

TEST_P(CliIntegrationFormatTest, FormatsInputFileWithSettingsIntoOutputFile)
{
    const TestUtils::TempFile input(GetParam().input, ".cpp");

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
        "SpacesSizeTwo",
        R"(indent:
  style: spaces
  size: 2
)",
        R"(int main() {
  return 0;
}
)"
    },
    FormatFileCase{
        "TabsSizeFour",
        R"(indent:
  style: tabs
  size: 4
)",
        "int main() {\n\t\t\t\treturn 0;\n}\n"
    },
    FormatFileCase{
        "KeepIndent",
        R"(indent:
  style: keep
)",
        "int main() {\n\t  return 0;\n}\n",
        "int main() {\n\t  return 0;\n}\n"
    },
    FormatFileCase{
        "AllmanBraces",
        R"(braces:
  style: allman
)",
        "int main()\n{\n    return 0;\n}\n"
    },
    FormatFileCase{
        "SingleLineAttach",
        R"(braces:
  single_line: attach
)",
        "int main() {\n    return 0;\n}\n",
        "int main() { return 0; }\n"
    },
    FormatFileCase{
        "SingleLineAllman",
        R"(braces:
  single_line: allman
)",
        "int main()\n{\n    return 0;\n}\n",
        "int main() { return 0; }\n"
    },
    FormatFileCase{
        "NormalizeIndent",
        R"(indent:
  style: normalize
)",
        "int main() {\n  return 0;\n}\n",
        "int main() {\n  return 0;\n}\n"
    }
),
::testing::PrintToStringParamName());

//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

struct CliFailureCase
{
    test_case_name name;
    std::string arguments;
    bool with_input_file = false;
};

DEFINE_TEST_PARAM_PRINT_OPERATOR(CliFailureCase)

class CliIntegrationFailureTest : public CliIntegrationTest<CliFailureCase> {};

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
::testing::PrintToStringParamName());

