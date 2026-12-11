#include "FileWriter.h"

#include <fstream>
#include <stdexcept>

#include "Logger/Logger.h"

namespace Tools
{

void FileWriter::WriteFile(const std::filesystem::path& path, const std::string& content)
{
    LOG_TRACE(std::string("Writing file: ") + path.string());

    std::ofstream out(path, std::ios_base::out | std::ios_base::binary);

    if (!out.is_open())
    {
        throw std::runtime_error("Cannot open file for writing: " + path.string());
    }

    out.write(content.data(), static_cast<std::streamsize>(content.size()));

    if (!out)
    {
        throw std::runtime_error("Cannot write file: " + path.string());
    }
}

}  // namespace Tools
