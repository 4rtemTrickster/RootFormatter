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

/// Shared helpers for launching RootFormatter in integration tests.
class CliRunner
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
        // cmd /c strips the first and last quote when the command has several quotes.
        // The outer pair of quotes takes that stripping on itself.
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

template <typename Param>
class CliIntegrationTest : public ::testing::TestWithParam<Param>, public CliRunner
{
};

/// Non-parameterized scenarios: exit codes and stdout output.
class CliIntegrationEdgeTest : public ::testing::Test, public CliRunner
{
};

}  // namespace

//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

struct FormatFileCase
{
    test_case_name name;
    std::string settings_yaml;
    std::string expected_output;
    std::string input = R"(int main() {
return 0;
}
)";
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
        test_case_name("SpacesSizeTwo"),
        R"(Indent:
  Style: Spaces
  Size: 2
)",
        R"(int main() {
  return 0;
}
)"
    },
    FormatFileCase{
        test_case_name("TabsSizeFour"),
        R"(Indent:
  Style: Tabs
  Size: 4
)",
        "int main() {\n\t\t\t\treturn 0;\n}\n"
    },
    FormatFileCase{
        test_case_name("KeepIndent"),
        R"(Indent:
  Style: Keep
)",
        "int main() {\n\t  return 0;\n}\n",
        "int main() {\n\t  return 0;\n}\n"
    },
    FormatFileCase{
        test_case_name("AllmanBraces"),
        R"(Braces:
  Style: Allman
)",
        "int main()\n{\n    return 0;\n}\n"
    },
    FormatFileCase{
        test_case_name("SingleLineAttach"),
        R"(Braces:
  SingleLine: Attach
)",
        "int main() {\n    return 0;\n}\n",
        "int main() { return 0; }\n"
    },
    FormatFileCase{
        test_case_name("SingleLineAllman"),
        R"(Braces:
  SingleLine: Allman
)",
        "int main()\n{\n    return 0;\n}\n",
        "int main() { return 0; }\n"
    },
    FormatFileCase{
        test_case_name("NormalizeIndent"),
        R"(Indent:
  Style: Normalize
)",
        "int main() {\n  return 0;\n}\n",
        "int main() {\n  return 0;\n}\n"
    },
    FormatFileCase{
        test_case_name("CrlfLineEndings"),
        R"(LineEndings: Crlf
)",
        // Indent is unset, so only the line endings change.
        "int main() {\r\nreturn 0;\r\n}\r\n"
    },
    FormatFileCase{
        test_case_name("KeepLineEndings"),
        R"(LineEndings: Keep
)",
        "int main() {\r\nreturn 0;\r\n}\r\n",
        "int main() {\r\nreturn 0;\r\n}\r\n"
    },
    FormatFileCase{
        test_case_name("BlankLinesCountsAndRemoval"),
        R"(BlankLines:
  KeepMaxBlankLinesInDeclarations: 2
  RemoveBlankLinesAfterOpenBraceInCode: true
  RemoveBlankLinesBeforeCloseBraceInCode: true
  CountOfBlankLines:
    AroundFunctionDefinitions: 2
)",
        "void f()\n{\n    g();\n}\n\n\nvoid h()\n{\n}\n",
        "void f()\n{\n\n    g();\n\n}\n\n\n\nvoid h()\n{\n}\n"
    }
),
::testing::PrintToStringParamName());

//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

struct CliFailureCase
{
    test_case_name name;
    std::string arguments;
    std::optional<std::string> settings_yaml;
    bool with_input_file = false;
};

DEFINE_TEST_PARAM_PRINT_OPERATOR(CliFailureCase)

class CliIntegrationFailureTest : public CliIntegrationTest<CliFailureCase> {};

TEST_P(CliIntegrationFailureTest, ReturnsNonZeroExitCode)
{
    const CliFailureCase& test_case = GetParam();

    std::string arguments = test_case.arguments;

    std::optional<TestUtils::TempFile> settings;
    if (test_case.settings_yaml)
    {
        settings.emplace(*test_case.settings_yaml, ".yaml");
        arguments += " -s " + quote(settings->path());
    }

    std::optional<TestUtils::TempFile> input;
    if (test_case.with_input_file)
    {
        input.emplace(R"(int x;
)", ".cpp");
        arguments += " " + quote(input->path());
    }

    EXPECT_NE(0, run_root_formatter(arguments + " > nul 2>&1"));
}

INSTANTIATE_TEST_SUITE_P(FailingInvocations, CliIntegrationFailureTest, ::testing::Values
(
    CliFailureCase{
        .name = test_case_name("UnknownOption"),
        .arguments = "--definitely-not-an-option"
    },
    CliFailureCase{
        .name = test_case_name("MissingInputFile"),
        .arguments = "definitely_missing_input.cpp"
    },
    CliFailureCase{
        .name = test_case_name("MissingSettingsFile"),
        .arguments = "-s definitely_missing_settings.yaml",
        .with_input_file = true
    },
    CliFailureCase{
        .name = test_case_name("InvalidSettingsContent"),
        .arguments = "",
        .settings_yaml = "Indent: [unclosed\n",
        .with_input_file = true
    },
    CliFailureCase{
        .name = test_case_name("NegativeBlankLinesCount"),
        .arguments = "",
        .settings_yaml = "BlankLines:\n  KeepMaxBlankLinesInCode: -1\n",
        .with_input_file = true
    }
),
::testing::PrintToStringParamName());

//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

TEST_F(CliIntegrationEdgeTest, HelpExitsZero)
{
    EXPECT_EQ(0, run_root_formatter("--help > nul 2>&1"));
}

TEST_F(CliIntegrationEdgeTest, VersionExitsZero)
{
    EXPECT_EQ(0, run_root_formatter("--version > nul 2>&1"));
}

TEST_F(CliIntegrationEdgeTest, WritesFormattedSourceToStdoutByDefault)
{
    const TestUtils::TempFile input(R"(int main() {
return 0;
}
)", ".cpp");

    const std::filesystem::path output = input.path().string() + ".stdout.txt";
    std::error_code error;
    std::filesystem::remove(output, error);

    EXPECT_EQ(0, run_root_formatter(quote(input.path()) + " > " + quote(output)));
    // No --settings: nothing is formatted, the source comes back unchanged.
    EXPECT_EQ(R"(int main() {
return 0;
}
)", read_all(output));

    std::filesystem::remove(output, error);
}

namespace
{

/// Messy source: odd indentation, trailing whitespace, blank runs, a blank
/// next to a brace and no final newline. With no settings given, none of it
/// may change.
const char* const MESSY_SOURCE = "int main() {\n\t return 0;   \n}\n\n\n\nvoid g()\n{\n\n}\nint x = 1;";

}  // namespace

TEST_F(CliIntegrationEdgeTest, NoSettingsLeaveMessyFileUnchanged)
{
    const TestUtils::TempFile input(MESSY_SOURCE, ".cpp");

    const std::filesystem::path output = input.path().string() + ".formatted.cpp";
    std::error_code error;
    std::filesystem::remove(output, error);

    EXPECT_EQ(0, run_root_formatter("-o " + quote(output) + " " + quote(input.path())));
    EXPECT_EQ(MESSY_SOURCE, read_all(output));

    std::filesystem::remove(output, error);
}

TEST_F(CliIntegrationEdgeTest, EmptySettingsFileLeavesMessyFileUnchanged)
{
    const TestUtils::TempFile input(MESSY_SOURCE, ".cpp");
    const TestUtils::TempFile settings("", ".yaml");

    const std::filesystem::path output = input.path().string() + ".formatted.cpp";
    std::error_code error;
    std::filesystem::remove(output, error);

    EXPECT_EQ(0, run_root_formatter("-s " + quote(settings.path()) + " -o " + quote(output) + " " + quote(input.path())));
    EXPECT_EQ(MESSY_SOURCE, read_all(output));

    std::filesystem::remove(output, error);
}

TEST_F(CliIntegrationEdgeTest, UnwritableOutputFails)
{
    const TestUtils::TempFile input(R"(int x;
)", ".cpp");
    const std::filesystem::path directory = input.path().parent_path();

    EXPECT_NE(0, run_root_formatter("-o " + quote(directory) + " " + quote(input.path()) + " > nul 2>&1"));
}

TEST_F(CliIntegrationEdgeTest, RuntimeDependencyIsDeployedNextToExecutable)
{
#ifdef ROOTFORMATTER_RUNTIME_DEPENDENCY
    // vcpkg deploys the DLLs it installs, but tree-sitter-cpp is built from
    // source, so the build itself must copy it next to the CLI. Without it a
    // clean build produces a CLI that cannot start (0xC0000135).
    const std::filesystem::path executable(ROOTFORMATTER_EXE_PATH);
    const std::filesystem::path dependency = executable.parent_path() / ROOTFORMATTER_RUNTIME_DEPENDENCY;

    EXPECT_TRUE(std::filesystem::exists(dependency))
        << "Missing runtime dependency next to the CLI: " << dependency;
#else
    GTEST_SKIP() << "tree-sitter-cpp is not a shared library; nothing to deploy";
#endif
}

