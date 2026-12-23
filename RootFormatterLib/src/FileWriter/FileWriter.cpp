#include "FileWriter.h"

#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <system_error>

#include "Logger/Logger.h"

namespace Tools
{

void FileWriter::WriteFile(const std::filesystem::path& path, const std::string& content)
{
    LOG_TRACE(std::string("Writing file: ") + path.string());

    // Write next to the target and move it into place: a failed write must
    // not truncate the destination (it may be the input file of this run).
    std::filesystem::path temporary = path;
    temporary += ".tmp";

    try
    {
        {
            std::ofstream out(temporary, std::ios_base::out | std::ios_base::binary);

            if (!out.is_open())
            {
                throw std::runtime_error("Cannot open file for writing: " + temporary.string());
            }

            out.write(content.data(), static_cast<std::streamsize>(content.size()));
            out.close();

            if (!out)
            {
                throw std::runtime_error("Cannot write file: " + temporary.string());
            }
        }

        std::filesystem::rename(temporary, path);
    }
    catch (...)
    {
        std::error_code error;
        std::filesystem::remove(temporary, error);
        throw;
    }
}

}  // namespace Tools
