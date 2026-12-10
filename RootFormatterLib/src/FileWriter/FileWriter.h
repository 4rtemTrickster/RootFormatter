#pragma once

#include <filesystem>
#include <string>

namespace Tools
{

class FileWriter final
{
public:
    static void WriteFile(const std::filesystem::path& path, const std::string& content);


    FileWriter() = delete;
    FileWriter(const FileWriter&) = delete;
    FileWriter(FileWriter&&) = delete;
    ~FileWriter() = delete;

    FileWriter& operator = (const FileWriter&) = delete;
    FileWriter& operator = (FileWriter&&) = delete;

};

}  // namespace Tools
