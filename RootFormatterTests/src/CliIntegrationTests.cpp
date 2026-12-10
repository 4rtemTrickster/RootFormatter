#include <gtest/gtest.h>

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <system_error>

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

TEST(CliIntegration, FormatsInputFileWithSettingsIntoOutputFile)
{
    const TestUtils::TempFile input("int main() {\nreturn 0;\n}\n", ".cpp");
    const TestUtils::TempFile settings("indent:\n  style: spaces\n  width: 2\n", ".yaml");

    const std::filesystem::path output = input.path().string() + ".formatted.cpp";
    std::error_code error;
    std::filesystem::remove(output, error);

    const int exit_code = run_root_formatter(
        "-s " + quote(settings.path())
        + " -o " + quote(output)
        + " " + quote(input.path()));

    EXPECT_EQ(0, exit_code);
    EXPECT_EQ("int main() {\n  return 0;\n}\n", read_all(output));

    std::filesystem::remove(output, error);
}

TEST(CliIntegration, FailsOnUnknownOption)
{
    EXPECT_NE(0, run_root_formatter("--definitely-not-an-option > nul 2>&1"));
}

TEST(CliIntegration, FailsOnMissingSettingsFile)
{
    const TestUtils::TempFile input("int x;\n", ".cpp");

    EXPECT_NE(0, run_root_formatter(
        "-s definitely_missing_settings.yaml " + quote(input.path()) + " > nul 2>&1"));
}

TEST(CliIntegration, FailsOnMissingInputFile)
{
    EXPECT_NE(0, run_root_formatter("definitely_missing_input.cpp > nul 2>&1"));
}
