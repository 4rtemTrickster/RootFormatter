#include <gtest/gtest.h>

#include <stdexcept>
#include <string>

#include "Settings/Settings.h"
#include "TestUtils.h"

TEST(Settings, DefaultsWhenDocumentIsEmpty)
{
    TestUtils::EnsureLogger();

    const Settings settings = Settings::FromString("");

    EXPECT_EQ(settings.indent_style(), IndentStyle::Spaces);
    EXPECT_EQ(settings.indent_width(), 4u);
}

TEST(Settings, DefaultsWhenIndentSectionAbsent)
{
    TestUtils::EnsureLogger();

    const Settings settings = Settings::FromString("other: value\n");

    EXPECT_EQ(settings, Settings{});
}

TEST(Settings, ParsesSpacesStyle)
{
    TestUtils::EnsureLogger();

    const Settings settings = Settings::FromString("indent:\n  style: spaces\n  width: 2\n");

    EXPECT_EQ(settings.indent_style(), IndentStyle::Spaces);
    EXPECT_EQ(settings.indent_width(), 2u);
}

TEST(Settings, ParsesTabsStyle)
{
    TestUtils::EnsureLogger();

    const Settings settings = Settings::FromString("indent:\n  style: tabs\n  width: 8\n");

    EXPECT_EQ(settings.indent_style(), IndentStyle::Tabs);
    EXPECT_EQ(settings.indent_width(), 8u);
}

TEST(Settings, RejectsUnknownIndentStyle)
{
    TestUtils::EnsureLogger();

    EXPECT_THROW(
        (void)Settings::FromString("indent:\n  style: bananas\n"),
        std::exception);
}

TEST(Settings, RejectsNonMappingDocument)
{
    TestUtils::EnsureLogger();

    EXPECT_THROW(
        (void)Settings::FromString("- a\n- b\n"),
        std::exception);
}

TEST(Settings, RejectsNonMappingIndentSection)
{
    TestUtils::EnsureLogger();

    EXPECT_THROW(
        (void)Settings::FromString("indent: 4\n"),
        std::exception);
}

TEST(Settings, RejectsNonPositiveIndentWidth)
{
    TestUtils::EnsureLogger();

    EXPECT_THROW((void)Settings::FromString("indent:\n  width: 0\n"), std::exception);
    EXPECT_THROW((void)Settings::FromString("indent:\n  width: -1\n"), std::exception);
}

TEST(Settings, RejectsNonNumericIndentWidth)
{
    TestUtils::EnsureLogger();

    EXPECT_THROW(
        (void)Settings::FromString("indent:\n  width: abc\n"),
        std::exception);
}

TEST(Settings, ReadsSettingsFromFile)
{
    TestUtils::EnsureLogger();

    const TestUtils::TempFile file("indent:\n  style: tabs\n  width: 3\n", ".yaml");

    const Settings settings = Settings::FromFile(file.path());

    EXPECT_EQ(settings.indent_style(), IndentStyle::Tabs);
    EXPECT_EQ(settings.indent_width(), 3u);
}

TEST(Settings, ThrowsOnMissingFile)
{
    TestUtils::EnsureLogger();

    EXPECT_THROW(
        (void)Settings::FromFile("definitely_missing_settings_12345.yaml"),
        std::runtime_error);
}
