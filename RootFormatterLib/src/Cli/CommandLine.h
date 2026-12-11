#pragma once

#include <filesystem>
#include <optional>
#include <string>
#include <vector>

struct CommandLineOptions
{
    std::optional<std::filesystem::path> settings_path;
    std::optional<std::filesystem::path> input_path;
    std::optional<std::filesystem::path> output_path;

    bool help = false;
    bool version = false;
};

/// Разбор аргументов командной строки.
/// Класс ничего не печатает и не завершает процесс: решения принимает main.
class CommandLine final
{
public:
    [[nodiscard]]
    static CommandLineOptions Parse(int argc, const char* const argv[]);

    [[nodiscard]]
    static CommandLineOptions Parse(const std::vector<std::string>& args);

    [[nodiscard]]
    static std::string HelpText();

    CommandLine() = delete;
    CommandLine(const CommandLine&) = delete;
    CommandLine(CommandLine&&) = delete;
    ~CommandLine() = delete;

    CommandLine& operator = (const CommandLine&) = delete;
    CommandLine& operator = (CommandLine&&) = delete;
};
