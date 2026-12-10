#include <gtest/gtest.h>

#include <stdexcept>
#include <string>

#include "FileReader/FileReader.h"
#include "TestUtils.h"

TEST(FileReader, ReadsExactContentWithCrlf)
{
    TestUtils::EnsureLogger();

    const std::string content = "line1\r\nline2\r\n";
    const TestUtils::TempFile file(content);

    EXPECT_EQ(Tools::FileReader::ReadFile(file.path()), content);
}

TEST(FileReader, ReadsEmptyFileAsEmptyString)
{
    TestUtils::EnsureLogger();

    const TestUtils::TempFile file("");

    EXPECT_EQ(Tools::FileReader::ReadFile(file.path()), "");
}

TEST(FileReader, ThrowsOnMissingFile)
{
    TestUtils::EnsureLogger();

    EXPECT_THROW(
        (void)Tools::FileReader::ReadFile("definitely_missing_file_12345.cpp"),
        std::runtime_error);
}

TEST(FileReader, DoesNotAppendNullTerminator)
{
    TestUtils::EnsureLogger();

    const std::string content = "int main() {}";
    const TestUtils::TempFile file(content);

    const std::string read = Tools::FileReader::ReadFile(file.path());

    ASSERT_EQ(read.size(), content.size());
    EXPECT_EQ(read.back(), '}');
}

TEST(FileReader, PreservesEmbeddedNullBytes)
{
    TestUtils::EnsureLogger();

    const std::string content("a\0b", 3);
    const TestUtils::TempFile file(content);

    const std::string read = Tools::FileReader::ReadFile(file.path());

    ASSERT_EQ(read.size(), 3u);
    EXPECT_EQ(read, content);
}
