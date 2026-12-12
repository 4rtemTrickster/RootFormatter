#pragma once

#include <cstddef>
#include <filesystem>
#include <optional>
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

enum class LineEndingStyle
{
    Lf,
    Crlf,
    Keep,
    Normalize,
};

/// Поведение форматирования отступов внутри блоков namespace.
enum class NamespaceStyle
{
    Leave,    // отступ внутри namespace присутствует (текущее поведение по умолчанию)
    Indent,   // отступ внутри namespace явно включён (то же поведение, что Leave)
    NoIndent, // отступа внутри namespace не добавляется
};

/// Настройки форматирования.
/// Неизменяемый объект: настройки создаются фабриками и затем только читаются.
class Settings final
{
public:
    static constexpr std::size_t DEFAULT_INDENT_SIZE = 4;
    static constexpr std::size_t MAX_INDENT_SIZE = 16;

    Settings() = default;

    Settings
    (
          IndentStyle indent_style
        , std::size_t indent_size
        , BraceStyle brace_style = BraceStyle::Leave
        , BraceStyle single_line_brace_style = BraceStyle::Leave
        , LineEndingStyle line_ending = LineEndingStyle::Keep
        , std::optional<bool> around_operators = std::nullopt
        , std::optional<bool> after_comma = std::nullopt
        , std::optional<bool> before_keyword_parens = std::nullopt
        , NamespaceStyle namespace_style = NamespaceStyle::Leave
    );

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
    [[nodiscard]]
    LineEndingStyle line_ending() const noexcept { return m_line_ending; }

    /// Пробелы вокруг операторов; nullopt — не менять (keep).
    [[nodiscard]]
    std::optional<bool> around_operators() const noexcept { return m_around_operators; }

    /// Пробел после запятой; nullopt — не менять (keep).
    [[nodiscard]]
    std::optional<bool> after_comma() const noexcept { return m_after_comma; }

    /// Пробел перед скобкой ключевого слова; nullopt — не менять (keep).
    [[nodiscard]]
    std::optional<bool> before_keyword_parens() const noexcept { return m_before_keyword_parens; }

    /// Поведение отступов внутри блоков namespace.
    [[nodiscard]]
    NamespaceStyle namespace_style() const noexcept { return m_namespace_style; }

    bool operator == (const Settings&) const = default;

private:

    IndentStyle m_indent_style = IndentStyle::Spaces;
    std::size_t m_indent_size = DEFAULT_INDENT_SIZE;
    BraceStyle m_brace_style = BraceStyle::Leave;
    BraceStyle m_single_line_brace_style = BraceStyle::Leave;
    LineEndingStyle m_line_ending = LineEndingStyle::Keep;
    std::optional<bool> m_around_operators;
    std::optional<bool> m_after_comma;
    std::optional<bool> m_before_keyword_parens;
    NamespaceStyle m_namespace_style = NamespaceStyle::Leave;
};
