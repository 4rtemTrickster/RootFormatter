#include <exception>
#include <filesystem>
#include <iostream>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>

#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif

#include "Cli/CommandLine.h"
#include "FileReader/FileReader.h"
#include "FileWriter/FileWriter.h"
#include "Formatter/Formatter.h"
#include "Logger/Logger.h"
#include "Settings/Settings.h"
#include "Tools/Tools.h"

#ifndef ROOTFORMATTER_VERSION
#define ROOTFORMATTER_VERSION "0.0.0"
#endif

namespace
{

constexpr std::string_view PROGRAM_NAME        = "RootFormatter ";
constexpr std::string_view INPUT_REQUIRED_ERROR = "Error: input file is required\n\n";

void write_output(const std::optional<std::filesystem::path>& output_path, const std::string& text)
{
    if (!output_path)
    {
#ifdef _WIN32
        // Бинарный режим: перенаправленный stdout должен совпадать с выводом
        // в файл (-o) байт в байт, без CRLF-трансляции CRT.
        if (_setmode(_fileno(stdout), _O_BINARY) == -1)
        {
            throw std::runtime_error("Cannot switch stdout to binary mode");
        }
#endif
        std::cout << text;

        if (!std::cout)
        {
            throw std::runtime_error("Cannot write to stdout");
        }

        return;
    }

    Tools::FileWriter::WriteFile(*output_path, text);
}

}  // namespace

int main(int argc, char* argv[])
{
    try
    {
        Logging::Logger::Init();
    }
    catch (const std::exception& ex)
    {
        std::cerr << "Warning: logging disabled: " << ex.what() << '\n';
    }

    CommandLineOptions options;
    try
    {
        options = CommandLine::Parse(argc, argv);
    }
    catch (const std::exception& ex)
    {
        Tools::print_exceptions(ex);
        std::cerr << '\n' << CommandLine::HelpText();
        return 1;
    }

    try
    {
        if (options.help)
        {
            std::cout << CommandLine::HelpText();
            return 0;
        }

        if (options.version)
        {
            std::cout << PROGRAM_NAME.data() << ROOTFORMATTER_VERSION << '\n';
            return 0;
        }

        if (!options.input_path)
        {
            std::cerr << INPUT_REQUIRED_ERROR.data() << CommandLine::HelpText();
            return 1;
        }

        const Settings settings = options.settings_path
            ? Settings::FromFile(*options.settings_path)
            : Settings{};

        const std::string source = Tools::FileReader::ReadFile(*options.input_path);

        Formatter formatter(settings);

        write_output(options.output_path, formatter.format(source));

        return 0;
    }
    catch (const std::exception& ex)
    {
        Tools::print_exceptions(ex);
        LOG_ERROR(std::string("Fatal error: ") + ex.what());
        return 1;
    }
}
