#include <gtest/gtest.h>

#include <stdexcept>
#include <string>
#include <vector>

#include "Cli/CommandLine.h"

TEST(CommandLine, ParsesLongSettingsOption)
{
    const CommandLineOptions options =
        CommandLine::Parse({"--settings", "config.yaml", "input.cpp"});

    ASSERT_TRUE(options.settings_path.has_value());
    EXPECT_EQ(options.settings_path->string(), "config.yaml");
    ASSERT_TRUE(options.input_path.has_value());
    EXPECT_EQ(options.input_path->string(), "input.cpp");
    EXPECT_FALSE(options.output_path.has_value());
    EXPECT_FALSE(options.help);
    EXPECT_FALSE(options.version);
}

TEST(CommandLine, ParsesShortSettingsOption)
{
    const CommandLineOptions options = CommandLine::Parse({"-s", "config.yaml", "input.cpp"});

    ASSERT_TRUE(options.settings_path.has_value());
    EXPECT_EQ(options.settings_path->string(), "config.yaml");
}

TEST(CommandLine, ParsesOutputOption)
{
    const CommandLineOptions options =
        CommandLine::Parse({"-o", "out.cpp", "input.cpp"});

    ASSERT_TRUE(options.output_path.has_value());
    EXPECT_EQ(options.output_path->string(), "out.cpp");
    ASSERT_TRUE(options.input_path.has_value());
}

TEST(CommandLine, ParsesHelpAndVersionFlags)
{
    EXPECT_TRUE(CommandLine::Parse({"--help"}).help);
    EXPECT_TRUE(CommandLine::Parse({"-h"}).help);
    EXPECT_TRUE(CommandLine::Parse({"--version"}).version);
    EXPECT_TRUE(CommandLine::Parse({"-v"}).version);
}

TEST(CommandLine, ThrowsWhenSettingsValueMissing)
{
    EXPECT_THROW((void)CommandLine::Parse({"--settings"}), std::runtime_error);
}

TEST(CommandLine, ThrowsOnUnknownOption)
{
    EXPECT_THROW((void)CommandLine::Parse({"--nonsense"}), std::runtime_error);
}

TEST(CommandLine, HelpTextMentionsOptions)
{
    const std::string help = CommandLine::HelpText();

    EXPECT_NE(help.find("--settings"), std::string::npos);
    EXPECT_NE(help.find("--output"), std::string::npos);
    EXPECT_NE(help.find("--help"), std::string::npos);
}

TEST(CommandLine, ParsesArgcArgv)
{
    const char* argv[] = {"RootFormatter", "--settings", "config.yaml", "input.cpp"};

    const CommandLineOptions options = CommandLine::Parse(4, argv);

    ASSERT_TRUE(options.settings_path.has_value());
    EXPECT_EQ(options.settings_path->string(), "config.yaml");
    ASSERT_TRUE(options.input_path.has_value());
    EXPECT_EQ(options.input_path->string(), "input.cpp");
}
