#include "Settings.h"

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
constexpr std::string_view STYLE_KEY      = "style";
constexpr std::string_view WIDTH_KEY      = "width";

constexpr std::string_view SPACES_STYLE = "spaces";
constexpr std::string_view TABS_STYLE   = "tabs";

void warn_unknown_keys
(
      const YAML::Node& node
    , const std::string& section
    , std::initializer_list<std::string_view> known_keys
)
{
    for (const auto& entry : node)
    {
        const std::string key = entry.first.as<std::string>();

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

Settings::Settings(IndentStyle indent_style, std::size_t indent_width)
    : m_indent_style(indent_style)
    , m_indent_width(indent_width)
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

    if (const YAML::Node indent = root[std::string(INDENT_SECTION)])
    {
        if (!indent.IsMap())
        {
            throw std::runtime_error("'indent' must be a YAML mapping");
        }

        if (const YAML::Node style_node = indent[std::string(STYLE_KEY)])
        {
            const std::string value = style_node.as<std::string>();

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
            const long long parsed_width = width_node.as<long long>();

            if (parsed_width <= 0)
            {
                throw std::runtime_error("Indent width must be positive");
            }

            width = static_cast<std::size_t>(parsed_width);
        }

        warn_unknown_keys(indent, std::string(INDENT_SECTION), {STYLE_KEY, WIDTH_KEY});
    }

    warn_unknown_keys(root, std::string{}, {INDENT_SECTION});

    return Settings(style, width);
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

