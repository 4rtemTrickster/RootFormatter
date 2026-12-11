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

constexpr std::string_view INDENT_SECTION = "indent";
constexpr std::string_view BRACES_SECTION = "braces";
constexpr std::string_view STYLE_KEY      = "style";
constexpr std::string_view WIDTH_KEY      = "width";
constexpr std::string_view SINGLE_LINE_KEY = "single_line";

constexpr std::string_view SPACES_STYLE = "spaces";
constexpr std::string_view TABS_STYLE   = "tabs";

constexpr std::string_view LEAVE_STYLE  = "leave";
constexpr std::string_view ATTACH_STYLE = "attach";
constexpr std::string_view ALLMAN_STYLE = "allman";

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
    , std::size_t indent_width
    , BraceStyle brace_style
    , BraceStyle single_line_brace_style
)
    : m_indent_style(indent_style)
    , m_indent_width(indent_width)
    , m_brace_style(brace_style)
    , m_single_line_brace_style(single_line_brace_style)
{
    if (0 == m_indent_width)
    {
        throw std::invalid_argument("Indent width must be positive");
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

    IndentStyle style = IndentStyle::Spaces;
    std::size_t width = Settings::DEFAULT_INDENT_WIDTH;
    BraceStyle brace_style = BraceStyle::Leave;
    BraceStyle single_line_brace_style = BraceStyle::Leave;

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
            else
            {
                throw std::runtime_error("Unknown indent style: " + value);
            }
        }

        if (const YAML::Node width_node = indent[std::string(WIDTH_KEY)])
        {
            // Разбираем как знаковое число, чтобы отрицательное значение
            // давало понятную ошибку, а не переполнение при приведении к size_t.
            const auto parsed_width = width_node.as<std::int64_t>();

            if (parsed_width <= 0)
            {
                throw std::runtime_error("Indent width must be positive");
            }

            width = static_cast<std::size_t>(parsed_width);
        }

        warn_unknown_keys(indent, std::string(INDENT_SECTION), {STYLE_KEY, WIDTH_KEY});
    }

    warn_unknown_keys(root, std::string{}, {INDENT_SECTION, BRACES_SECTION});

    return Settings(style, width, brace_style, single_line_brace_style);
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

