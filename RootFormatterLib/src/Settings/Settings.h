#pragma once

#include <cstddef>
#include <filesystem>
#include <string_view>

enum class IndentStyle
{
    Spaces,
    Tabs,
    Keep,
    Normalize,
};

enum class BraceStyle
{
    Leave,
    Attach,
    Allman,
};

/// Настройки форматирования.
/// Неизменяемый объект: настройки создаются фабриками и затем только читаются.
class Settings final
{
public:
    static constexpr std::size_t DEFAULT_INDENT_SIZE = 4;
    static constexpr std::size_t MAX_INDENT_SIZE = 16;

    Settings() = default;
    Settings(IndentStyle indent_style, std::size_t indent_size,
             BraceStyle brace_style = BraceStyle::Leave,
             BraceStyle single_line_brace_style = BraceStyle::Leave);

    [[nodiscard]]
    static Settings FromString(std::string_view yaml);

    [[nodiscard]]
    static Settings FromFile(const std::filesystem::path& path);

    [[nodiscard]]
    IndentStyle indent_style() const noexcept { return m_indent_style; }
    [[nodiscard]]
    std::size_t indent_size() const noexcept { return m_indent_size; }
    [[nodiscard]]
    BraceStyle brace_style() const noexcept { return m_brace_style; }
    [[nodiscard]]
    BraceStyle single_line_brace_style() const noexcept { return m_single_line_brace_style; }

    bool operator == (const Settings&) const = default;

private:

    IndentStyle m_indent_style = IndentStyle::Spaces;
    std::size_t m_indent_size = DEFAULT_INDENT_SIZE;
    BraceStyle m_brace_style = BraceStyle::Leave;
    BraceStyle m_single_line_brace_style = BraceStyle::Leave;
};
