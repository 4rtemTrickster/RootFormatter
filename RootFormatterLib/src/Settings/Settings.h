#pragma once

#include <cstddef>
#include <filesystem>
#include <string_view>

enum class IndentStyle
{
    Spaces,
    Tabs,
};

/// Настройки форматирования.
/// Неизменяемый объект: настройки создаются фабриками и затем только читаются.
class Settings final
{
public:
    Settings() = default;
    Settings(IndentStyle indent_style, std::size_t indent_width);

    /// Разбирает YAML-документ вида:
    /// indent:
    ///   style: spaces   # spaces | tabs
    ///   width: 4
    [[nodiscard]] static Settings FromString(std::string_view yaml);

    /// Читает файл через Tools::FileReader и разбирает его как YAML.
    [[nodiscard]] static Settings FromFile(const std::filesystem::path& path);

    [[nodiscard]] IndentStyle indent_style() const noexcept { return m_indent_style; }
    [[nodiscard]] std::size_t indent_width() const noexcept { return m_indent_width; }

    bool operator == (const Settings&) const = default;

private:
    IndentStyle m_indent_style = IndentStyle::Spaces;
    std::size_t m_indent_width = 4;
};
