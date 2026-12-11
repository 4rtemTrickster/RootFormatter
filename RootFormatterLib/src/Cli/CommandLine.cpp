#include "CommandLine.h"

#include <cstddef>
#include <exception>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>

#pragma warning(push, 0)
#include <boost/program_options.hpp>
#pragma warning(pop)

namespace
{

namespace po = boost::program_options;

constexpr std::string_view OPTIONS_CAPTION      = "Options";
constexpr std::string_view HELP_OPTION          = "help,h";
constexpr std::string_view HELP_DESCRIPTION     = "Show this help message";
constexpr std::string_view VERSION_OPTION       = "version,v";
constexpr std::string_view VERSION_DESCRIPTION  = "Show version";
constexpr std::string_view SETTINGS_OPTION      = "settings,s";
constexpr std::string_view SETTINGS_DESCRIPTION = "Path to YAML settings file";
constexpr std::string_view OUTPUT_OPTION        = "output,o";
constexpr std::string_view OUTPUT_DESCRIPTION   = "Output file (default: stdout)";
constexpr std::string_view INPUT_OPTION         = "input";
constexpr std::string_view INPUT_DESCRIPTION    = "Input C++ source file";

constexpr std::string_view SETTINGS_VARIABLE = "settings";
constexpr std::string_view INPUT_VARIABLE    = "input";
constexpr std::string_view OUTPUT_VARIABLE   = "output";
constexpr std::string_view HELP_VARIABLE     = "help";
constexpr std::string_view VERSION_VARIABLE  = "version";

constexpr std::string_view USAGE_TEXT       = "Usage: RootFormatter [options] <input>\n\n";
constexpr std::string_view DESCRIPTION_TEXT = "Formats C++ source code.\n\n";

constexpr int POSITIONAL_INPUT_COUNT = 1;

po::options_description make_options()
{
    po::options_description options{std::string(OPTIONS_CAPTION)};
    options.add_options()
        (HELP_OPTION.data(),     HELP_DESCRIPTION.data()                                )
        (VERSION_OPTION.data(),  VERSION_DESCRIPTION.data()                             )
        (SETTINGS_OPTION.data(), po::value<std::string>(),  SETTINGS_DESCRIPTION.data() )
        (OUTPUT_OPTION.data(),   po::value<std::string>(),  OUTPUT_DESCRIPTION.data()   )
        (INPUT_OPTION.data(),    po::value<std::string>(),  INPUT_DESCRIPTION.data()    )
    ;

    return options;
}

po::positional_options_description make_positional_options()
{
    po::positional_options_description positional;
    positional.add(INPUT_VARIABLE.data(), POSITIONAL_INPUT_COUNT);
    return positional;
}

}  // namespace

CommandLineOptions CommandLine::Parse(int argc, const char* const argv[])
{
    std::vector<std::string> args;
    if (argc > 1)
    {
        args.reserve(static_cast<std::size_t>(argc - 1));
    }

    for (int i = 1; i < argc; ++i)
    {
        args.emplace_back(argv[i]);
    }

    return Parse(args);
}

CommandLineOptions CommandLine::Parse(const std::vector<std::string>& args)
try
{
    const po::options_description options = make_options();
    const po::positional_options_description positional = make_positional_options();

    po::variables_map variables;
    po::store(po::command_line_parser(args).options(options).positional(positional).run(), variables);
    po::notify(variables);

    CommandLineOptions result;

    if (variables.count(SETTINGS_VARIABLE.data()) > 0)
    {
        result.settings_path = variables[SETTINGS_VARIABLE.data()].as<std::string>();
    }

    if (variables.count(INPUT_VARIABLE.data()) > 0)
    {
        result.input_path = variables[INPUT_VARIABLE.data()].as<std::string>();
    }

    if (variables.count(OUTPUT_VARIABLE.data()) > 0)
    {
        result.output_path = variables[OUTPUT_VARIABLE.data()].as<std::string>();
    }

    result.help = variables.count(HELP_VARIABLE.data()) > 0;
    result.version = variables.count(VERSION_VARIABLE.data()) > 0;

    return result;
}
catch (const po::error& error)
{
    std::throw_with_nested(std::runtime_error("Command line parsing error: " + std::string(error.what())));
}
catch (...)
{
    std::throw_with_nested(std::runtime_error("Command line parsing error"));
}

std::string CommandLine::HelpText()
{
    std::ostringstream stream;
    stream << USAGE_TEXT.data();
    stream << DESCRIPTION_TEXT.data();
    stream << make_options() << '\n';
    return stream.str();
}
