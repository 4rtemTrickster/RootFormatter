#include "FileReader.h"

#include <fstream>
#include <sstream>
#include <stdexcept>

#include "Logger/Logger.h"

namespace Tools
{

// TODO(4rtemTrickster): Loading the whole file at once is probably not the best idea,
// though source files bigger than 2 or 4 GB are unlikely to ever appear.
std::string FileReader::ReadFile(const std::filesystem::path& path)
{
    LOG_TRACE(std::string("Reading file: ") + path.string());

    // Binary mode is required: on Windows text mode converts CRLF to LF
    // and breaks the match between the read size and the real file size.
    std::ifstream fs(path, std::ios_base::in | std::ios_base::binary);

    if (!fs.is_open())
    {
        throw std::runtime_error("Cannot open file: " + path.string());
    }

    fs.seekg(0, std::ios_base::end);
    const std::ifstream::pos_type file_size = fs.tellg();

    if (std::ifstream::pos_type(-1) == file_size)
    {
        std::stringstream ss;
        ss << "Can't get current position of the get pointer!\n";
        ss << "File: ";
        ss << path.string();

        throw std::runtime_error(ss.str());
    }

    const std::streamsize size = static_cast<std::streamsize>(file_size);

    std::string ret;
    fs.seekg(0, std::ifstream::beg);
    ret.resize(static_cast<std::size_t>(file_size));
    fs.read(ret.data(), size);

    if (fs.gcount() != size)
    {
        throw std::runtime_error("Cannot read whole file: " + path.string());
    }

    return ret;
}

}  // namespace Tools
