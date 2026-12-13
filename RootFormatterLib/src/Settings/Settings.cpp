#include "Settings.h"

#include <cctype>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <initializer_list>
#include <stdexcept>
#include <string>
#include <string_view>

#pragma warning(push, 0)
#include <yaml-cpp/yaml.h>
#pragma warning(pop)

#include "FileReader/FileReader.h"
#include "Logger/Logger.h"

namespace
{

constexpr std::string_view INDENT_SECTION       = "Indent";
constexpr std::string_view BRACES_SECTION       = "Braces";
constexpr std::string_view LINE_ENDINGS_SECTION = "LineEndings";
constexpr std::string_view SPACING_SECTION      = "Spacing";
constexpr std::string_view STYLE_KEY            = "Style";
constexpr std::string_view SIZE_KEY             = "Size";
constexpr std::string_view SINGLE_LINE_KEY      = "SingleLine";
constexpr std::string_view AROUND_OPERATORS_KEY = "AroundOperators";
constexpr std::string_view AFTER_COMMA_KEY      = "AfterComma";
constexpr std::string_view KEYWORD_PARENS_KEY   = "BeforeKeywordParens";

/// Старое имя SIZE_KEY: поддерживается только для явной ошибки миграции.
constexpr std::string_view RENAMED_WIDTH_KEY = "Width";

constexpr std::string_view SPACES_STYLE    = "Spaces";
constexpr std::string_view TABS_STYLE      = "Tabs";
constexpr std::string_view KEEP_STYLE      = "Keep";
constexpr std::string_view NORMALIZE_STYLE = "Normalize";

constexpr std::string_view LEAVE_STYLE  = "Leave";
constexpr std::string_view ATTACH_STYLE = "Attach";
constexpr std::string_view ALLMAN_STYLE = "Allman";

/// Ключ настройки отступов внутри блоков namespace, теперь внутри секции Indent.
constexpr std::string_view NAMESPACE_INDENT_KEY             = "NamespaceIndent";
constexpr std::string_view NAMESPACE_INDENT_LEAVE_STYLE     = "Leave";
constexpr std::string_view NAMESPACE_INDENT_INDENT_STYLE    = "Indent";
constexpr std::string_view NAMESPACE_INDENT_NO_INDENT_STYLE = "NoIndent";

constexpr std::string_view LF_STYLE   = "Lf";
constexpr std::string_view CRLF_STYLE = "Crlf";

BraceStyle parse_brace_style(const std::string& value, const std::string_view style_name)
{
    if (std::string_view(value) == LEAVE_STYLE)
    {
        return BraceStyle::Leave;
    }

    if (std::string_view(value) == ATTACH_STYLE)
    {
        return BraceStyle::Attach;
    }

    if (std::string_view(value) == ALLMAN_STYLE)
    {
        return BraceStyle::Allman;
    }

    throw std::runtime_error("Unknown " + std::string(style_name) + " style: " + value);
}

LineEndingStyle parse_line_ending_style(const std::string& value)
{
    if (std::string_view(value) == LF_STYLE)
    {
        return LineEndingStyle::Lf;
    }

    if (std::string_view(value) == CRLF_STYLE)
    {
        return LineEndingStyle::Crlf;
    }

    if (std::string_view(value) == KEEP_STYLE)
    {
        return LineEndingStyle::Keep;
    }

    if (std::string_view(value) == NORMALIZE_STYLE)
    {
        return LineEndingStyle::Normalize;
    }

    throw std::runtime_error("Unknown line endings style: " + value);
}

NamespaceStyle parse_namespace_style(const std::string& value)
{
    if (std::string_view(value) == NAMESPACE_INDENT_LEAVE_STYLE)
    {
        return NamespaceStyle::Leave;
    }

    if (std::string_view(value) == NAMESPACE_INDENT_INDENT_STYLE)
    {
        return NamespaceStyle::Indent;
    }

    if (std::string_view(value) == NAMESPACE_INDENT_NO_INDENT_STYLE)
    {
        return NamespaceStyle::NoIndent;
    }

    throw std::runtime_error("Unknown namespace style: " + value);
}

/// Значение spacing-ключа: отсутствие или явный null означают keep (nullopt).
std::optional<bool> parse_optional_bool(const YAML::Node& node, const std::string_view key_name)
{
    if (!node || node.IsNull())
    {
        return std::nullopt;
    }

    if (!node.IsScalar())
    {
        throw std::runtime_error("spacing." + std::string(key_name) + " must be a boolean");
    }

    try
    {
        return node.as<bool>();
    }
    catch (const YAML::Exception&)
    {
        throw std::runtime_error("spacing." + std::string(key_name) + " must be a boolean");
    }
}

bool equals_case_insensitive(const std::string_view lhs, const std::string_view rhs)
{
    if (lhs.size() != rhs.size())
    {
        return false;
    }

    for (std::size_t i = 0; i < lhs.size(); ++i)
    {
        const auto left  = static_cast<unsigned char>(lhs[i]);
        const auto right = static_cast<unsigned char>(rhs[i]);

        if (std::tolower(left) != std::tolower(right))
        {
            return false;
        }
    }

    return true;
}

/// Неизвестные ключи терпимы (их можно не понимать), но ключ, отличающийся от
/// известного только регистром, почти наверняка опечатка: молча проигнорировать
/// его значит применить дефолты вместо настроек пользователя. Поэтому он
/// приводит к ошибке с подсказкой.
void warn_unknown_keys
(
      const YAML::Node& node
    , const std::string& section
    , std::initializer_list<std::string_view> known_keys
)
{
    for (const auto& entry : node)
    {
        const auto key = entry.first.as<std::string>();
        const std::string full_key = section.empty() ? key : section + "." + key;

        bool is_known = false;
        for (const std::string_view known_key : known_keys)
        {
            if (std::string_view(key) == known_key)
            {
                is_known = true;
                break;
            }

            if (equals_case_insensitive(key, known_key))
            {
                throw std::runtime_error("Unknown settings key: " + full_key + " (did you mean '" + std::string(known_key) + "'?)");
            }
        }

        if (!is_known)
        {
            LOG_WARN(std::string("Unknown settings key: ") + full_key);
        }
    }
}

}  // namespace

Settings::Settings
(
      IndentStyle indent_style
    , std::size_t indent_size
    , BraceStyle brace_style
    , BraceStyle single_line_brace_style
    , LineEndingStyle line_ending
    , std::optional<bool> around_operators
    , std::optional<bool> after_comma
    , std::optional<bool> before_keyword_parens
    , NamespaceStyle namespace_style
)
    : m_indent_style(indent_style)
    , m_indent_size(indent_size)
    , m_brace_style(brace_style)
    , m_single_line_brace_style(single_line_brace_style)
    , m_line_ending(line_ending)
    , m_around_operators(around_operators)
    , m_after_comma(after_comma)
    , m_before_keyword_parens(before_keyword_parens)
    , m_namespace_style(namespace_style)
{
    if (0 == m_indent_size)
    {
        throw std::invalid_argument("Indent size must be positive");
    }

    if (m_indent_size > MAX_INDENT_SIZE)
    {
        throw std::invalid_argument("Indent size is too large (max " + std::to_string(MAX_INDENT_SIZE) + ")");
    }
}

Settings Settings::FromString(std::string_view yaml)
try
{
    const YAML::Node root = YAML::Load(std::string(yaml));

    if (!root || root.IsNull())
    {
        return Settings{};
    }

    if (!root.IsMap())
    {
        throw std::runtime_error("Settings root must be a YAML mapping");
    }

    IndentStyle style                  = IndentStyle::Spaces;
    std::size_t size                   = Settings::DEFAULT_INDENT_SIZE;
    BraceStyle brace_style             = BraceStyle::Leave;
    BraceStyle single_line_brace_style = BraceStyle::Leave;
    LineEndingStyle line_ending        = LineEndingStyle::Keep;
    std::optional<bool> around_operators;
    std::optional<bool> after_comma;
    std::optional<bool> before_keyword_parens;
    NamespaceStyle namespace_style     = NamespaceStyle::Leave;

    if (const YAML::Node spacing = root[std::string(SPACING_SECTION)])
    {
        if (!spacing.IsMap())
        {
            throw std::runtime_error("'spacing' must be a YAML mapping");
        }

        around_operators      = parse_optional_bool(spacing[std::string(AROUND_OPERATORS_KEY)], AROUND_OPERATORS_KEY);
        after_comma           = parse_optional_bool(spacing[std::string(AFTER_COMMA_KEY)], AFTER_COMMA_KEY);
        before_keyword_parens = parse_optional_bool(spacing[std::string(KEYWORD_PARENS_KEY)], KEYWORD_PARENS_KEY);

        warn_unknown_keys(spacing, std::string(SPACING_SECTION), {AROUND_OPERATORS_KEY, AFTER_COMMA_KEY, KEYWORD_PARENS_KEY});
    }

    if (const YAML::Node line_endings_node = root[std::string(LINE_ENDINGS_SECTION)])
    {
        if (!line_endings_node.IsScalar())
        {
            throw std::runtime_error("'line_endings' must be a scalar");
        }

        line_ending = parse_line_ending_style(line_endings_node.as<std::string>());
    }

    if (const YAML::Node braces = root[std::string(BRACES_SECTION)])
    {
        if (!braces.IsMap())
        {
            throw std::runtime_error("'braces' must be a YAML mapping");
        }

        if (const YAML::Node brace_style_node = braces[std::string(STYLE_KEY)])
        {
            brace_style = parse_brace_style(brace_style_node.as<std::string>(), "brace");
        }

        if (const YAML::Node single_line_node = braces[std::string(SINGLE_LINE_KEY)])
        {
            single_line_brace_style = parse_brace_style(single_line_node.as<std::string>(), "single-line brace");
        }

        warn_unknown_keys(braces, std::string(BRACES_SECTION), {STYLE_KEY, SINGLE_LINE_KEY});
    }

    if (const YAML::Node indent = root[std::string(INDENT_SECTION)])
    {
        if (!indent.IsMap())
        {
            throw std::runtime_error("'indent' must be a YAML mapping");
        }

        if (const YAML::Node style_node = indent[std::string(STYLE_KEY)])
        {
            const auto value = style_node.as<std::string>();

            if (std::string_view(value) == SPACES_STYLE)
            {
                style = IndentStyle::Spaces;
            }
            else if (std::string_view(value) == TABS_STYLE)
            {
                style = IndentStyle::Tabs;
            }
            else if (std::string_view(value) == KEEP_STYLE)
            {
                style = IndentStyle::Keep;
            }
            else if (std::string_view(value) == NORMALIZE_STYLE)
            {
                style = IndentStyle::Normalize;
            }
            else
            {
                throw std::runtime_error("Unknown indent style: " + value);
            }
        }

        if (const YAML::Node size_node = indent[std::string(SIZE_KEY)])
        {
            // Разбираем как знаковое число, чтобы отрицательное значение
            // давало понятную ошибку, а не переполнение при приведении к size_t.
            const auto parsed_size = size_node.as<std::int64_t>();

            if (parsed_size <= 0)
            {
                throw std::runtime_error("Indent size must be positive");
            }

            const auto parsed_size_t = static_cast<std::size_t>(parsed_size);

            if (parsed_size_t > Settings::MAX_INDENT_SIZE)
            {
                throw std::runtime_error("Indent size is too large (max " + std::to_string(Settings::MAX_INDENT_SIZE) + ")");
            }

            size = parsed_size_t;
        }

        // Старый ключ width переименован в size. Явная ошибка, а не молчаливое
        // игнорирование, чтобы пользователь старых конфигов увидел сообщение.
        // Регистр не важен: старая схема была строчной.
        for (const auto& entry : indent)
        {
            if (equals_case_insensitive(entry.first.as<std::string>(), RENAMED_WIDTH_KEY))
            {
                throw std::runtime_error("Settings key 'Indent.Width' was renamed to 'Indent.Size'");
            }
        }

        if (const YAML::Node namespace_indent_node = indent[std::string(NAMESPACE_INDENT_KEY)])
        {
            namespace_style = parse_namespace_style(namespace_indent_node.as<std::string>());
        }

        warn_unknown_keys(indent, std::string(INDENT_SECTION), {STYLE_KEY, SIZE_KEY, NAMESPACE_INDENT_KEY});
    }

    warn_unknown_keys(root, std::string{}, {INDENT_SECTION, BRACES_SECTION, LINE_ENDINGS_SECTION, SPACING_SECTION});

    return Settings(style, size, brace_style, single_line_brace_style, line_ending, around_operators, after_comma, before_keyword_parens, namespace_style);
}
catch (...)
{
    std::throw_with_nested(std::runtime_error("Settings parsing error"));
}

Settings Settings::FromFile(const std::filesystem::path& path)
try
{
    return FromString(Tools::FileReader::ReadFile(path));
}
catch (...)
{
    std::throw_with_nested(std::runtime_error("Cannot load settings from file: " + path.string()));
}

