#pragma once

#include <cstddef>
#include <initializer_list>
#include <optional>
#include <string>
#include <string_view>

#pragma warning(push, 0)
#include <yaml-cpp/yaml.h>
#pragma warning(pop)

#include "Settings.h"

/**
 * @brief Internal YAML parsing helpers of the settings loader.
 */
namespace SettingsDetail
{

inline constexpr std::string_view INDENT_SECTION          = "Indent";
inline constexpr std::string_view BRACES_SECTION          = "Braces";
inline constexpr std::string_view LINE_ENDINGS_SECTION    = "LineEndings";
inline constexpr std::string_view FINAL_NEWLINE_KEY       = "FinalNewline";
inline constexpr std::string_view SPACING_SECTION         = "Spacing";
inline constexpr std::string_view STYLE_KEY               = "Style";
inline constexpr std::string_view SIZE_KEY                = "Size";
inline constexpr std::string_view SINGLE_LINE_KEY         = "SingleLine";
inline constexpr std::string_view AROUND_OPERATORS_KEY    = "AroundOperators";
inline constexpr std::string_view AFTER_COMMA_KEY         = "AfterComma";
inline constexpr std::string_view KEYWORD_PARENS_KEY      = "BeforeKeywordParens";
inline constexpr std::string_view INSIDE_PARENS_KEY       = "InsideParentheses";
inline constexpr std::string_view INSIDE_EMPTY_PARENS_KEY = "InsideEmptyParentheses";
inline constexpr std::string_view INSIDE_BRACES_KEY       = "InsideBraces";
inline constexpr std::string_view INSIDE_EMPTY_BRACES_KEY = "InsideEmptyBraces";
inline constexpr std::string_view INSIDE_ANGLES_KEY       = "InsideAngleBrackets";
inline constexpr std::string_view INSIDE_EMPTY_ANGLES_KEY = "InsideEmptyAngleBrackets";
inline constexpr std::string_view BEFORE_ANGLES_KEY       = "BeforeAngleBrackets";
inline constexpr std::string_view TYPE_MODIFIERS_KEY      = "TypeModifiers";
inline constexpr std::string_view VARIABLES_KEY           = "Variables";
inline constexpr std::string_view PARAMETERS_KEY          = "Parameters";
inline constexpr std::string_view RETURN_TYPE_KEY         = "ReturnType";

inline constexpr std::string_view BLANK_LINES_SECTION                        = "BlankLines";
inline constexpr std::string_view KEEP_MAX_IN_DECLARATIONS_KEY               = "KeepMaxBlankLinesInDeclarations";
inline constexpr std::string_view KEEP_MAX_IN_CODE_KEY                       = "KeepMaxBlankLinesInCode";
inline constexpr std::string_view REMOVE_AFTER_OPEN_BRACE_IN_DECLARATIONS_KEY   = "RemoveBlankLinesAfterOpenBraceInDeclarations";
inline constexpr std::string_view REMOVE_BEFORE_CLOSE_BRACE_IN_DECLARATIONS_KEY = "RemoveBlankLinesBeforeCloseBraceInDeclarations";
inline constexpr std::string_view REMOVE_AFTER_OPEN_BRACE_IN_CODE_KEY           = "RemoveBlankLinesAfterOpenBraceInCode";
inline constexpr std::string_view REMOVE_BEFORE_CLOSE_BRACE_IN_CODE_KEY         = "RemoveBlankLinesBeforeCloseBraceInCode";
inline constexpr std::string_view COUNT_OF_BLANK_LINES_KEY                   = "CountOfBlankLines";
inline constexpr std::string_view AROUND_CLASS_STRUCT_ENUM_KEY               = "AroundClassStructEnumDefinition";
inline constexpr std::string_view AROUND_FUNCTION_DECLARATIONS_KEY           = "AroundFunctionDeclarations";
inline constexpr std::string_view AROUND_FUNCTION_DEFINITIONS_KEY            = "AroundFunctionDefinitions";
inline constexpr std::string_view AROUND_SINGLE_LINE_FUNCTION_KEY            = "AroundSingleLineFunctionDefinition";
inline constexpr std::string_view AROUND_NAMESPACES_KEY                      = "AroundNamespaces";
inline constexpr std::string_view AROUND_OTHER_KEY                           = "AroundOtherDefinitionsAndDeclarations";
inline constexpr std::string_view BEFORE_ACCESS_SPECIFIER_KEY                = "BeforeAccessSpecifier";
inline constexpr std::string_view AFTER_ACCESS_SPECIFIER_KEY                 = "AfterAccessSpecifier";

// Old name of SIZE_KEY: supported only to report an explicit migration error.
inline constexpr std::string_view RENAMED_WIDTH_KEY = "Width";

inline constexpr std::string_view SPACES_STYLE    = "Spaces";
inline constexpr std::string_view TABS_STYLE      = "Tabs";
inline constexpr std::string_view KEEP_STYLE      = "Keep";
inline constexpr std::string_view NORMALIZE_STYLE = "Normalize";

inline constexpr std::string_view ATTACH_STYLE = "Attach";
inline constexpr std::string_view ALLMAN_STYLE = "Allman";

// Namespace indent setting key, now inside the Indent section.
inline constexpr std::string_view NAMESPACE_INDENT_KEY             = "NamespaceIndent";
inline constexpr std::string_view NAMESPACE_INDENT_KEEP_STYLE      = "Keep";
inline constexpr std::string_view NAMESPACE_INDENT_INDENT_STYLE    = "Indent";
inline constexpr std::string_view NAMESPACE_INDENT_NO_INDENT_STYLE = "NoIndent";

inline constexpr std::string_view LF_STYLE   = "Lf";
inline constexpr std::string_view CRLF_STYLE = "Crlf";

inline constexpr std::string_view ADD_STYLE    = "Add";
inline constexpr std::string_view REMOVE_STYLE = "Remove";

inline constexpr std::string_view LEFT_STYLE   = "Left";
inline constexpr std::string_view MIDDLE_STYLE = "Middle";
inline constexpr std::string_view RIGHT_STYLE  = "Right";

BraceStyle parse_brace_style(const std::string& value, std::string_view style_name);

LineEndingStyle parse_line_ending_style(const std::string& value);

NamespaceStyle parse_namespace_style(const std::string& value);

FinalNewlineStyle parse_final_newline_style(const std::string& value);

TypeModifierSpacing parse_type_modifier_spacing(const std::string& value, std::string_view key_name);

// Spacing key value: absence or explicit null mean keep (nullopt).
std::optional<bool> parse_optional_bool(const YAML::Node& node, std::string_view key_name);

// Blank line count: absence or explicit null mean the default. Anything but
// an integer in [0, Settings::MAX_BLANK_LINES] is rejected with the key name.
std::size_t parse_count(const YAML::Node& node, std::string_view section, std::string_view key_name, std::size_t default_value);

// Boolean key value: absence or explicit null mean the default.
bool parse_bool(const YAML::Node& node, std::string_view section, std::string_view key_name, bool default_value);

/**
 * @brief The BlankLines section: blank line settings and the moved end-of-file style.
 */
struct ParsedBlankLines
{
    FinalNewlineStyle final_newline = FinalNewlineStyle::Keep;
    BlankLinesSettings blank_lines;
};

/**
 * @brief Parses the BlankLines mapping with the same validation as other sections.
 * @param node Value of the BlankLines key (must be a YAML mapping).
 * @return Parsed settings; absent keys keep their defaults.
 * @throws std::runtime_error on wrong types or out-of-range values.
 */
ParsedBlankLines parse_blank_lines_section(const YAML::Node& node);

bool equals_case_insensitive(std::string_view lhs, std::string_view rhs);

// Unknown keys are tolerated (they may just be not understood), but a key that
// differs from a known one only by case is almost certainly a typo: silently
// ignoring it means applying defaults instead of the user settings. So it
// produces an error with a hint.
void warn_unknown_keys
(
      const YAML::Node& node
    , const std::string& section
    , std::initializer_list<std::string_view> known_keys
);

}  // namespace SettingsDetail
