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
    Keep,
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

/**
 * @brief Handling of the final line break at the end of file.
 */
enum class FinalNewlineStyle
{
    Keep,   // leave the end of file as is
    Add,    // end the file with exactly one line break
    Remove, // end the file without a line break
};

/**
 * @brief Indentation behavior inside namespace blocks.
 */
enum class NamespaceStyle
{
    Keep,     // keep the text indentation as is
    Indent,   // add indentation inside a namespace block
    NoIndent, // remove indentation inside a namespace block
};

/**
 * @brief Spacing around pointer/reference modifiers (*, &, &&).
 */
enum class TypeModifierSpacing
{
    Keep,   // leave the source text as is
    Left,   // int& x  - the modifier is attached to the type
    Middle, // int & x - spaced on both sides
    Right,  // int &x   - the modifier is attached to the name
};

/**
 * @brief Pointer/reference modifier spacing per semantic location.
 */
struct TypeModifierSpacingSettings
{
    TypeModifierSpacing variables   = TypeModifierSpacing::Keep; // variable and field declarations
    TypeModifierSpacing parameters  = TypeModifierSpacing::Keep; // function, lambda, template parameters
    TypeModifierSpacing return_type = TypeModifierSpacing::Keep; // function and method return types

    /**
     * @brief Whether at least one location has a formatting style.
     * @return True when the spacing pass should run.
     */
    [[nodiscard]]
    bool has_value() const noexcept
    {
        return variables != TypeModifierSpacing::Keep
            || parameters != TypeModifierSpacing::Keep
            || return_type != TypeModifierSpacing::Keep;
    }

    bool operator == (const TypeModifierSpacingSettings&) const = default;
};

/**
 * @brief Exact number of blank lines around declarations and definitions.
 * The larger of the two neighbours' counts is applied between two items.
 * Unset (nullopt) means no opinion: a boundary between two items is
 * governed when either side is set, and an unset side counts as 0.
 */
struct BlankLineCounts
{
    std::optional<std::size_t> around_class_struct_enum_definition; // class, struct, union or enum with a body
    std::optional<std::size_t> around_function_declarations;
    std::optional<std::size_t> around_function_definitions;
    std::optional<std::size_t> around_single_line_function_definition; // body on one line, or "= default" / "= delete"
    std::optional<std::size_t> around_namespaces;
    std::optional<std::size_t> around_other_definitions_and_declarations; // variables, typedefs, preprocessor, ...
    std::optional<std::size_t> before_access_specifier;
    std::optional<std::size_t> after_access_specifier;

    /// True when any count is set: the blank line pass has work to do.
    [[nodiscard]] bool has_value() const noexcept
    {
        return around_class_struct_enum_definition.has_value()
            || around_function_declarations.has_value()
            || around_function_definitions.has_value()
            || around_single_line_function_definition.has_value()
            || around_namespaces.has_value()
            || around_other_definitions_and_declarations.has_value()
            || before_access_specifier.has_value()
            || after_access_specifier.has_value();
    }

    bool operator == (const BlankLineCounts&) const = default;
};

/**
 * @brief Blank lines between declarations and inside function bodies.
 * Unset (nullopt) fields leave their rules off; with no field set the
 * whole blank line pass is skipped.
 */
struct BlankLinesSettings
{
    std::optional<std::size_t> keep_max_in_declarations; // upper limit of blank lines at file, namespace and class scope
    std::optional<std::size_t> keep_max_in_code; // upper limit of blank lines inside function bodies
    std::optional<bool> remove_after_open_brace_in_declarations; // blank line right after '{' of declarations
    std::optional<bool> remove_before_close_brace_in_declarations; // blank line right before '}' of declarations
    std::optional<bool> remove_after_open_brace_in_code; // blank line right after '{' of code blocks
    std::optional<bool> remove_before_close_brace_in_code; // blank line right before '}' of code blocks
    BlankLineCounts count_of_blank_lines;

    /// True when any blank line rule is set: the blank line pass has work to do.
    [[nodiscard]] bool has_value() const noexcept
    {
        return keep_max_in_declarations.has_value()
            || keep_max_in_code.has_value()
            || remove_after_open_brace_in_declarations.has_value()
            || remove_before_close_brace_in_declarations.has_value()
            || remove_after_open_brace_in_code.has_value()
            || remove_before_close_brace_in_code.has_value()
            || count_of_blank_lines.has_value();
    }

    bool operator == (const BlankLinesSettings&) const = default;
};

/**
 * @brief Formatting settings.
 * Immutable object: settings are created by factories and then only read.
 */
class Settings final
{
public:
    static constexpr std::size_t DEFAULT_INDENT_SIZE = 4;
    static constexpr std::size_t MAX_INDENT_SIZE = 16;
    // Upper limit of every blank line count: the "around" counts insert lines.
    static constexpr std::size_t MAX_BLANK_LINES = 16;

    Settings() = default;

    Settings
    (
          IndentStyle indent_style
        , std::size_t indent_size
        , BraceStyle brace_style = BraceStyle::Keep
        , BraceStyle single_line_brace_style = BraceStyle::Keep
        , LineEndingStyle line_ending = LineEndingStyle::Keep
        , std::optional<bool> around_operators = std::nullopt
        , std::optional<bool> after_comma = std::nullopt
        , std::optional<bool> before_keyword_parens = std::nullopt
        , std::optional<bool> inside_parentheses = std::nullopt
        , std::optional<bool> inside_empty_parentheses = std::nullopt
        , std::optional<bool> inside_braces = std::nullopt
        , std::optional<bool> inside_empty_braces = std::nullopt
        , std::optional<bool> inside_angle_brackets = std::nullopt
        , std::optional<bool> inside_empty_angle_brackets = std::nullopt
        , std::optional<bool> before_angle_brackets = std::nullopt
        , TypeModifierSpacingSettings type_modifiers = {}
        , NamespaceStyle namespace_style = NamespaceStyle::Keep
        , FinalNewlineStyle final_newline = FinalNewlineStyle::Keep
        , BlankLinesSettings blank_lines = {}
    );

    [[nodiscard]]
    static Settings FromString(std::string_view yaml);

    [[nodiscard]]
    static Settings FromFile(const std::filesystem::path& path);

    /**
     * @brief Copy of the settings with the indent style and size replaced.
     * @param style New indent style.
     * @param size New indent size (validated like the constructor).
     * @return New settings object; every other field is kept.
     * @throws std::invalid_argument if the size is out of range.
     */
    [[nodiscard]]
    Settings with_indent(IndentStyle style, std::size_t size) const;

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

    /**
     * @brief Spaces around operators; nullopt means keep.
     * @return The setting value, or nullopt to keep.
     */
    [[nodiscard]]
    std::optional<bool> around_operators() const noexcept { return m_around_operators; }

    /**
     * @brief Space after a comma; nullopt means keep.
     * @return The setting value, or nullopt to keep.
     */
    [[nodiscard]]
    std::optional<bool> after_comma() const noexcept { return m_after_comma; }

    /**
     * @brief Space before a keyword paren; nullopt means keep.
     * @return The setting value, or nullopt to keep.
     */
    [[nodiscard]]
    std::optional<bool> before_keyword_parens() const noexcept { return m_before_keyword_parens; }

    /**
     * @brief Space inside non-empty round parentheses; nullopt means keep.
     * @return The setting value, or nullopt to keep.
     */
    [[nodiscard]]
    std::optional<bool> inside_parentheses() const noexcept { return m_inside_parentheses; }

    /**
     * @brief Space inside empty round parentheses; nullopt means keep.
     * @return The setting value, or nullopt to keep.
     */
    [[nodiscard]]
    std::optional<bool> inside_empty_parentheses() const noexcept { return m_inside_empty_parentheses; }

    /**
     * @brief Space inside non-empty curly braces; nullopt means keep.
     * @return The setting value, or nullopt to keep.
     */
    [[nodiscard]]
    std::optional<bool> inside_braces() const noexcept { return m_inside_braces; }

    /**
     * @brief Space inside empty curly braces; nullopt means keep.
     * @return The setting value, or nullopt to keep.
     */
    [[nodiscard]]
    std::optional<bool> inside_empty_braces() const noexcept { return m_inside_empty_braces; }

    /**
     * @brief Space inside non-empty template angle brackets; nullopt means keep.
     * @return The setting value, or nullopt to keep.
     */
    [[nodiscard]]
    std::optional<bool> inside_angle_brackets() const noexcept { return m_inside_angle_brackets; }

    /**
     * @brief Space inside empty template angle brackets (template<>); nullopt means keep.
     * @return The setting value, or nullopt to keep.
     */
    [[nodiscard]]
    std::optional<bool> inside_empty_angle_brackets() const noexcept { return m_inside_empty_angle_brackets; }

    /**
     * @brief Space before the opening '<' of a template list; nullopt means keep.
     * @return The setting value, or nullopt to keep.
     */
    [[nodiscard]]
    std::optional<bool> before_angle_brackets() const noexcept { return m_before_angle_brackets; }

    /**
     * @brief Pointer/reference modifier spacing per semantic location.
     * @return Modifier spacing for variables, parameters and return types.
     */
    [[nodiscard]]
    TypeModifierSpacingSettings type_modifiers() const noexcept { return m_type_modifiers; }

    /**
     * @brief Indentation behavior inside namespace blocks.
     * @return Namespace indentation style.
     */
    [[nodiscard]]
    NamespaceStyle namespace_style() const noexcept { return m_namespace_style; }

    /**
     * @brief Handling of the final line break at the end of file.
     * @return Final newline style.
     */
    [[nodiscard]]
    FinalNewlineStyle final_newline() const noexcept { return m_final_newline; }

    /**
     * @brief Blank lines between declarations and inside function bodies.
     * @return Blank line settings.
     */
    [[nodiscard]]
    BlankLinesSettings blank_lines() const noexcept { return m_blank_lines; }

    bool operator == (const Settings&) const = default;

private:

    IndentStyle m_indent_style = IndentStyle::Keep;
    std::size_t m_indent_size = DEFAULT_INDENT_SIZE;
    BraceStyle m_brace_style = BraceStyle::Keep;
    BraceStyle m_single_line_brace_style = BraceStyle::Keep;
    LineEndingStyle m_line_ending = LineEndingStyle::Keep;
    std::optional<bool> m_around_operators;
    std::optional<bool> m_after_comma;
    std::optional<bool> m_before_keyword_parens;
    std::optional<bool> m_inside_parentheses;
    std::optional<bool> m_inside_empty_parentheses;
    std::optional<bool> m_inside_braces;
    std::optional<bool> m_inside_empty_braces;
    std::optional<bool> m_inside_angle_brackets;
    std::optional<bool> m_inside_empty_angle_brackets;
    std::optional<bool> m_before_angle_brackets;
    TypeModifierSpacingSettings m_type_modifiers;
    NamespaceStyle m_namespace_style = NamespaceStyle::Keep;
    FinalNewlineStyle m_final_newline = FinalNewlineStyle::Keep;
    BlankLinesSettings m_blank_lines;
};
