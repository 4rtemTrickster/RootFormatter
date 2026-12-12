#include <gtest/gtest.h>

#include <stdexcept>
#include <string>

#include "FileReader/FileReader.h"
#include "TestPrint.h"
#include "TestUtils.h"

namespace
{

struct FileContentCase
{
    test_case_name name;
    std::string content;
};

DEFINE_TEST_PARAM_PRINT_OPERATOR(FileContentCase)

}  // namespace

class FileReaderContentTest : public ::testing::TestWithParam<FileContentCase> {};

TEST_P(FileReaderContentTest, ReadsExactContent)
{
    const TestUtils::TempFile file(GetParam().content);

    const std::string read = Tools::FileReader::ReadFile(file.path());

    ASSERT_EQ(read.size(), GetParam().content.size());
    EXPECT_EQ(read, GetParam().content);
}

INSTANTIATE_TEST_SUITE_P(FileContents, FileReaderContentTest, ::testing::Values
(
    FileContentCase{test_case_name("PlainText"),    "int main() {}"},
    FileContentCase{test_case_name("Crlf"),         "line1\r\nline2\r\n"},
    FileContentCase{test_case_name("Empty"),        ""},
    FileContentCase{test_case_name("EmbeddedNull"), std::string("a\0b", 3)}
),
::testing::PrintToStringParamName());

TEST(FileReaderTest, ThrowsOnMissingFile)
{
    EXPECT_THROW((void)Tools::FileReader::ReadFile("definitely_missing_file_12345.cpp"), std::runtime_error);
}
