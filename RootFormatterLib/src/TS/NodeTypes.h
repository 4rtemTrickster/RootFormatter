#pragma once

#include <cctype>
#include <string_view>

/**
 * @brief Shared classification of tree-sitter C++ node types.
 *
 * One table for every pass: the indent, spacing and brace passes must agree
 * on what a block or an atomic token is.
 */
namespace TS
{

inline constexpr std::string_view COMPOUND_STATEMENT     = "compound_statement";
inline constexpr std::string_view FIELD_DECLARATION_LIST = "field_declaration_list";
inline constexpr std::string_view DECLARATION_LIST       = "declaration_list";
inline constexpr std::string_view ENUMERATOR_LIST        = "enumerator_list";

inline constexpr std::string_view COMMENT            = "comment";
inline constexpr std::string_view STRING_LITERAL     = "string_literal";
inline constexpr std::string_view RAW_STRING_LITERAL = "raw_string_literal";
inline constexpr std::string_view CHAR_LITERAL       = "char_literal";
inline constexpr std::string_view STRING_CONTENT     = "string_content";
inline constexpr std::string_view RAW_STRING_CONTENT = "raw_string_content";

/**
 * @brief Whether the node type is a braced block that adds one indent level.
 * @param type tree-sitter node type.
 * @return True for the block containers.
 */
[[nodiscard]]
inline bool is_block_node(const std::string_view type)
{
    return type == COMPOUND_STATEMENT
        || type == FIELD_DECLARATION_LIST
        || type == DECLARATION_LIST
        || type == ENUMERATOR_LIST;
}

/**
 * @brief Whether the node type is a token whose content must not change.
 * @param type tree-sitter node type.
 * @return True for comments and literal content.
 */
[[nodiscard]]
inline bool is_atomic_token(const std::string_view type)
{
    return type == COMMENT
        || type == STRING_LITERAL
        || type == RAW_STRING_LITERAL
        || type == CHAR_LITERAL
        || type == STRING_CONTENT
        || type == RAW_STRING_CONTENT;
}

/**
 * @brief ASCII identifier character: letter, digit or underscore.
 * @param ch Character to check.
 * @return True for the characters that may continue an identifier.
 */
[[nodiscard]]
inline bool is_identifier_char(const char ch)
{
    const unsigned char value = static_cast<unsigned char>(ch);
    return std::isalnum(value) != 0 || value == '_';
}

}  // namespace TS
