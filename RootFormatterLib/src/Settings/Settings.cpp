#include "Settings.h"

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

constexpr std::string_view INDENT_SECTION       = "indent";
constexpr std::string_view BRACES_SECTION       = "braces";
constexpr std::string_view LINE_ENDINGS_SECTION = "line_endings";
constexpr std::string_view STYLE_KEY            = "style";
constexpr std::string_view SIZE_KEY             = "size";
constexpr std::string_view SINGLE_LINE_KEY      = "single_line";

/// Старое имя SIZE_KEY: поддерживается только для явной ошибки миграции.
constexpr std::string_view RENAMED_WIDTH_KEY = "width";

constexpr std::string_view SPACES_STYLE    = "spaces";
constexpr std::string_view TABS_STYLE      = "tabs";
constexpr std::string_view KEEP_STYLE      = "keep";
constexpr std::string_view NORMALIZE_STYLE = "normalize";

constexpr std::string_view LEAVE_STYLE  = "leave";
constexpr std::string_view ATTACH_STYLE = "attach";
constexpr std::string_view ALLMAN_STYLE = "allman";

constexpr std::string_view LF_STYLE   = "lf";
constexpr std::string_view CRLF_STYLE = "crlf";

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

        bool is_known = false;
        for (const std::string_view known_key : known_keys)
        {
            if (std::string_view(key) == known_key)
            {
                is_known = true;
                break;
            }
        }

        if (!is_known)
        {
            LOG_WARN(std::string("Unknown settings key: ") + (section.empty() ? key : section + "." + key));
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
)
    : m_indent_style(indent_style)
    , m_indent_size(indent_size)
    , m_brace_style(brace_style)
    , m_single_line_brace_style(single_line_brace_style)
    , m_line_ending(line_ending)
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

    if (const YAML::Node line_endings = root[std::string(LINE_ENDINGS_SECTION)])
    {
        if (!line_endings.IsMap())
        {
            throw std::runtime_error("'line_endings' must be a YAML mapping");
        }

        if (const YAML::Node style_node = line_endings[std::string(STYLE_KEY)])
        {
            line_ending = parse_line_ending_style(style_node.as<std::string>());
        }

        warn_unknown_keys(line_endings, std::string(LINE_ENDINGS_SECTION), {STYLE_KEY});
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
        if (const YAML::Node width_node = indent[std::string(RENAMED_WIDTH_KEY)])
        {
            throw std::runtime_error("Settings key 'indent.width' was renamed to 'indent.size'");
        }

        warn_unknown_keys(indent, std::string(INDENT_SECTION), {STYLE_KEY, SIZE_KEY});
    }

    warn_unknown_keys(root, std::string{}, {INDENT_SECTION, BRACES_SECTION, LINE_ENDINGS_SECTION});

    return Settings(style, size, brace_style, single_line_brace_style, line_ending);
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

