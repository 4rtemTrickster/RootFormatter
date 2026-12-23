#include <gtest/gtest.h>

#include <filesystem>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <system_error>

#include "FileWriter/FileWriter.h"
#include "TestUtils.h"

namespace
{

std::string read_all(const std::filesystem::path& path)
{
    std::ifstream in(path, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
}

}  // namespace

TEST(FileWriterTest, WritesContent)
{
    const TestUtils::TempFile file("");

    Tools::FileWriter::WriteFile(file.path(), "int x;\r\n");

    EXPECT_EQ("int x;\r\n", read_all(file.path()));
}

TEST(FileWriterTest, OverwritesExistingContent)
{
    const TestUtils::TempFile file("old content that is longer than the new one");

    Tools::FileWriter::WriteFile(file.path(), "new");

    EXPECT_EQ("new", read_all(file.path()));
}

TEST(FileWriterTest, FailedWriteKeepsTheTargetAndRemovesTheTemporaryFile)
{
    // A directory as the target: the temporary file is written, the rename fails.
    // The path comes from TempFile so the name does not clash between test processes.
    const std::filesystem::path directory = TestUtils::TempFile("").path();
    std::filesystem::remove(directory);
    std::filesystem::create_directory(directory);

    EXPECT_THROW(Tools::FileWriter::WriteFile(directory, "x"), std::runtime_error);

    EXPECT_TRUE(std::filesystem::is_directory(directory));
    EXPECT_FALSE(std::filesystem::exists(std::filesystem::path(directory.string() + ".tmp")));
}
