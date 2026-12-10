#include "CommandLine.h"

#include <cstddef>
#include <exception>
#include <sstream>
#include <stdexcept>

#pragma warning(push, 0)
#include <boost/program_options.hpp>
#pragma warning(pop)

namespace
{

namespace po = boost::program_options;

po::options_description make_options()
{
    po::options_description options("Options");
    options.add_options()
        ("help,h", "Show this help message")
        ("version,v", "Show version")
        ("settings,s", po::value<std::string>(), "Path to YAML settings file")
        ("output,o", po::value<std::string>(), "Output file (default: stdout)")
        ("input", po::value<std::string>(), "Input C++ source file");
    return options;
}

po::positional_options_description make_positional_options()
{
    po::positional_options_description positional;
    positional.add("input", 1);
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
{
    try
    {
        const po::options_description options = make_options();
        const po::positional_options_description positional = make_positional_options();

        po::variables_map variables;
        po::store(
            po::command_line_parser(args).options(options).positional(positional).run(),
            variables);
        po::notify(variables);

        CommandLineOptions result;

        if (variables.count("settings") > 0)
        {
            result.settings_path = variables["settings"].as<std::string>();
        }

        if (variables.count("input") > 0)
        {
            result.input_path = variables["input"].as<std::string>();
        }

        if (variables.count("output") > 0)
        {
            result.output_path = variables["output"].as<std::string>();
        }

        result.help = variables.count("help") > 0;
        result.version = variables.count("version") > 0;

        return result;
    }
    catch (const po::error& error)
    {
        std::throw_with_nested(
            std::runtime_error("Command line parsing error: " + std::string(error.what())));
    }
    catch (...)
    {
        std::throw_with_nested(std::runtime_error("Command line parsing error"));
    }
}

std::string CommandLine::HelpText()
{
    std::ostringstream stream;
    stream << "Usage: RootFormatter [options] <input>\n\n";
    stream << "Formats C++ source code.\n\n";
    stream << make_options() << '\n';
    return stream.str();
}
