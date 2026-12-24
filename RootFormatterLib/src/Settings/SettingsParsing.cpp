#include "Settings.h"

#include <cstddef>
#include <cstdint>
#include <exception>
#include <stdexcept>
#include <string>
#include <string_view>

#include "SettingsValueParsing.h"

Settings Settings::FromString(std::string_view yaml)
try
{
    using namespace SettingsDetail;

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
    BraceStyle brace_style             = BraceStyle::Keep;
    BraceStyle single_line_brace_style = BraceStyle::Keep;
    LineEndingStyle line_ending        = LineEndingStyle::Keep;
    std::optional<bool> around_operators;
    std::optional<bool> after_comma;
    std::optional<bool> before_keyword_parens;
    std::optional<bool> inside_parentheses;
    std::optional<bool> inside_empty_parentheses;
    std::optional<bool> inside_braces;
    std::optional<bool> inside_empty_braces;
    std::optional<bool> inside_angle_brackets;
    std::optional<bool> inside_empty_angle_brackets;
    std::optional<bool> before_angle_brackets;
    TypeModifierSpacingSettings type_modifiers;
    NamespaceStyle namespace_style     = NamespaceStyle::Keep;
    FinalNewlineStyle final_newline    = FinalNewlineStyle::Keep;
    BlankLinesSettings blank_lines;

    if (const YAML::Node spacing = root[std::string(SPACING_SECTION)])
    {
        if (!spacing.IsMap())
        {
            throw std::runtime_error("'spacing' must be a YAML mapping");
        }

        around_operators         = parse_optional_bool(spacing[std::string(AROUND_OPERATORS_KEY)], AROUND_OPERATORS_KEY);
        after_comma              = parse_optional_bool(spacing[std::string(AFTER_COMMA_KEY)], AFTER_COMMA_KEY);
        before_keyword_parens    = parse_optional_bool(spacing[std::string(KEYWORD_PARENS_KEY)], KEYWORD_PARENS_KEY);
        inside_parentheses       = parse_optional_bool(spacing[std::string(INSIDE_PARENS_KEY)], INSIDE_PARENS_KEY);
        inside_empty_parentheses = parse_optional_bool(spacing[std::string(INSIDE_EMPTY_PARENS_KEY)], INSIDE_EMPTY_PARENS_KEY);
        inside_braces               = parse_optional_bool(spacing[std::string(INSIDE_BRACES_KEY)], INSIDE_BRACES_KEY);
        inside_empty_braces         = parse_optional_bool(spacing[std::string(INSIDE_EMPTY_BRACES_KEY)], INSIDE_EMPTY_BRACES_KEY);
        inside_angle_brackets       = parse_optional_bool(spacing[std::string(INSIDE_ANGLES_KEY)], INSIDE_ANGLES_KEY);
        inside_empty_angle_brackets = parse_optional_bool(spacing[std::string(INSIDE_EMPTY_ANGLES_KEY)], INSIDE_EMPTY_ANGLES_KEY);
        before_angle_brackets       = parse_optional_bool(spacing[std::string(BEFORE_ANGLES_KEY)], BEFORE_ANGLES_KEY);

        if (const YAML::Node type_modifiers_node = spacing[std::string(TYPE_MODIFIERS_KEY)])
        {
            if (!type_modifiers_node.IsMap())
            {
                throw std::runtime_error("'spacing.typemodifiers' must be a YAML mapping");
            }

            if (const YAML::Node node = type_modifiers_node[std::string(VARIABLES_KEY)])
            {
                type_modifiers.variables = parse_type_modifier_spacing(node.as<std::string>(), VARIABLES_KEY);
            }

            if (const YAML::Node node = type_modifiers_node[std::string(PARAMETERS_KEY)])
            {
                type_modifiers.parameters = parse_type_modifier_spacing(node.as<std::string>(), PARAMETERS_KEY);
            }

            if (const YAML::Node node = type_modifiers_node[std::string(RETURN_TYPE_KEY)])
            {
                type_modifiers.return_type = parse_type_modifier_spacing(node.as<std::string>(), RETURN_TYPE_KEY);
            }

            warn_unknown_keys
            (
                  type_modifiers_node
                , std::string(SPACING_SECTION) + "." + std::string(TYPE_MODIFIERS_KEY)
                , {VARIABLES_KEY, PARAMETERS_KEY, RETURN_TYPE_KEY}
            );
        }

        warn_unknown_keys
        (
              spacing
            , std::string(SPACING_SECTION)
            , {
                  AROUND_OPERATORS_KEY
                , AFTER_COMMA_KEY
                , KEYWORD_PARENS_KEY
                , INSIDE_PARENS_KEY
                , INSIDE_EMPTY_PARENS_KEY
                , INSIDE_BRACES_KEY
                , INSIDE_EMPTY_BRACES_KEY
                , INSIDE_ANGLES_KEY
                , INSIDE_EMPTY_ANGLES_KEY
                , BEFORE_ANGLES_KEY
                , TYPE_MODIFIERS_KEY
              }
        );
    }

    if (const YAML::Node line_endings_node = root[std::string(LINE_ENDINGS_SECTION)])
    {
        if (!line_endings_node.IsScalar())
        {
            throw std::runtime_error("'line_endings' must be a scalar");
        }

        line_ending = parse_line_ending_style(line_endings_node.as<std::string>());
    }

    if (const YAML::Node blank_lines_node = root[std::string(BLANK_LINES_SECTION)])
    {
        const ParsedBlankLines parsed = parse_blank_lines_section(blank_lines_node);
        final_newline = parsed.final_newline;
        blank_lines = parsed.blank_lines;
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
            // Parse as a signed number so that a negative value
            // gives a clear error instead of overflow when cast to size_t.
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

        // The old width key was renamed to size. An explicit error instead of silent
        // ignoring, so users of old configs see the message.
        // Case does not matter: the old scheme was lowercase.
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

    warn_unknown_keys
    (
          root
        , std::string{}
        , {
              INDENT_SECTION
            , BRACES_SECTION
            , LINE_ENDINGS_SECTION
            , BLANK_LINES_SECTION
            , SPACING_SECTION
        }
    );

    return Settings
    (
          style
        , size
        , brace_style
        , single_line_brace_style
        , line_ending
        , around_operators
        , after_comma
        , before_keyword_parens
        , inside_parentheses
        , inside_empty_parentheses
        , inside_braces
        , inside_empty_braces
        , inside_angle_brackets
        , inside_empty_angle_brackets
        , before_angle_brackets
        , type_modifiers
        , namespace_style
        , final_newline
        , blank_lines
    );
}
catch (...)
{
    std::throw_with_nested(std::runtime_error("Settings parsing error"));
}
