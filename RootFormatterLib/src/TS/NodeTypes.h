#pragma once

#include <cctype>
#include <string_view>

/**
 * @brief The tree-sitter C++ vocabulary: every node, token, keyword and field
 * name the formatter refers to.
 *
 * One dictionary for every pass: the indent, spacing and brace passes must
 * agree on what a block or an atomic token is.
 */
namespace TS
{

//////////////////////////////////////////////////////////////////////////////
// Field names.
//////////////////////////////////////////////////////////////////////////////

inline constexpr std::string_view CONSEQUENCE_FIELD = "consequence";
inline constexpr std::string_view ALTERNATIVE_FIELD = "alternative";
inline constexpr std::string_view BODY_FIELD        = "body";
inline constexpr std::string_view DECLARATOR_FIELD  = "declarator";
inline constexpr std::string_view NAME_FIELD        = "name";
inline constexpr std::string_view CONDITION_FIELD   = "condition";
inline constexpr std::string_view TYPE_FIELD        = "type";

//////////////////////////////////////////////////////////////////////////////
// Statements and blocks.
//////////////////////////////////////////////////////////////////////////////

inline constexpr std::string_view COMPOUND_STATEMENT     = "compound_statement";
inline constexpr std::string_view FIELD_DECLARATION_LIST = "field_declaration_list";
inline constexpr std::string_view DECLARATION_LIST       = "declaration_list";
inline constexpr std::string_view ENUMERATOR_LIST        = "enumerator_list";
inline constexpr std::string_view CASE_STATEMENT         = "case_statement";
inline constexpr std::string_view IF_STATEMENT           = "if_statement";
inline constexpr std::string_view FOR_STATEMENT          = "for_statement";
inline constexpr std::string_view FOR_RANGE_LOOP         = "for_range_loop";
inline constexpr std::string_view WHILE_STATEMENT        = "while_statement";
inline constexpr std::string_view SWITCH_STATEMENT       = "switch_statement";
inline constexpr std::string_view DO_STATEMENT           = "do_statement";
inline constexpr std::string_view ELSE_CLAUSE            = "else_clause";
inline constexpr std::string_view CATCH_CLAUSE           = "catch_clause";
inline constexpr std::string_view FUNCTION_DEFINITION    = "function_definition";
inline constexpr std::string_view NAMESPACE_DEFINITION   = "namespace_definition";
inline constexpr std::string_view TRANSLATION_UNIT       = "translation_unit";
inline constexpr std::string_view LINKAGE_SPECIFICATION  = "linkage_specification";

//////////////////////////////////////////////////////////////////////////////
// Expressions and constructs.
//////////////////////////////////////////////////////////////////////////////

inline constexpr std::string_view ARGUMENT_LIST            = "argument_list";
inline constexpr std::string_view PARAMETER_LIST           = "parameter_list";
inline constexpr std::string_view PARENTHESIZED_EXPRESSION = "parenthesized_expression";
inline constexpr std::string_view CONDITION_CLAUSE         = "condition_clause";
inline constexpr std::string_view INITIALIZER_LIST         = "initializer_list";
inline constexpr std::string_view FIELD_INITIALIZER_LIST   = "field_initializer_list";
inline constexpr std::string_view CONDITIONAL_EXPRESSION   = "conditional_expression";
inline constexpr std::string_view BINARY_EXPRESSION        = "binary_expression";
inline constexpr std::string_view ASSIGNMENT_EXPRESSION    = "assignment_expression";
inline constexpr std::string_view UNARY_EXPRESSION         = "unary_expression";
inline constexpr std::string_view POINTER_EXPRESSION       = "pointer_expression";
inline constexpr std::string_view UPDATE_EXPRESSION        = "update_expression";
inline constexpr std::string_view FIELD_EXPRESSION         = "field_expression";
inline constexpr std::string_view QUALIFIED_IDENTIFIER     = "qualified_identifier";
inline constexpr std::string_view OPERATOR_NAME            = "operator_name";
inline constexpr std::string_view TEMPLATE_ARGUMENT_LIST   = "template_argument_list";
inline constexpr std::string_view TEMPLATE_PARAMETER_LIST  = "template_parameter_list";
inline constexpr std::string_view CAST_EXPRESSION          = "cast_expression";
inline constexpr std::string_view SIZEOF_EXPRESSION        = "sizeof_expression";
inline constexpr std::string_view NEW_EXPRESSION           = "new_expression";

//////////////////////////////////////////////////////////////////////////////
// Declarations and declarators.
//////////////////////////////////////////////////////////////////////////////

inline constexpr std::string_view DECLARATION                    = "declaration";
inline constexpr std::string_view FIELD_DECLARATION              = "field_declaration";
inline constexpr std::string_view PARAMETER_DECLARATION          = "parameter_declaration";
inline constexpr std::string_view OPTIONAL_PARAMETER_DECLARATION = "optional_parameter_declaration";
inline constexpr std::string_view VARIADIC_PARAMETER_DECLARATION = "variadic_parameter_declaration";
inline constexpr std::string_view INIT_DECLARATOR                = "init_declarator";
inline constexpr std::string_view ENUMERATOR                     = "enumerator";
inline constexpr std::string_view FUNCTION_DECLARATOR            = "function_declarator";
inline constexpr std::string_view ABSTRACT_FUNCTION_DECLARATOR   = "abstract_function_declarator";
inline constexpr std::string_view POINTER_DECLARATOR             = "pointer_declarator";
inline constexpr std::string_view REFERENCE_DECLARATOR           = "reference_declarator";
inline constexpr std::string_view ABSTRACT_POINTER_DECLARATOR    = "abstract_pointer_declarator";
inline constexpr std::string_view ABSTRACT_REFERENCE_DECLARATOR  = "abstract_reference_declarator";
inline constexpr std::string_view TRAILING_RETURN_TYPE           = "trailing_return_type";
inline constexpr std::string_view TYPE_DESCRIPTOR                = "type_descriptor";
inline constexpr std::string_view ALIAS_DECLARATION              = "alias_declaration";
inline constexpr std::string_view TYPE_DEFINITION                = "type_definition";
inline constexpr std::string_view ACCESS_SPECIFIER               = "access_specifier";
inline constexpr std::string_view CLASS_SPECIFIER                = "class_specifier";
inline constexpr std::string_view STRUCT_SPECIFIER               = "struct_specifier";
inline constexpr std::string_view UNION_SPECIFIER                = "union_specifier";
inline constexpr std::string_view ENUM_SPECIFIER                 = "enum_specifier";
inline constexpr std::string_view TEMPLATE_DECLARATION           = "template_declaration";
inline constexpr std::string_view DEFAULT_METHOD_CLAUSE          = "default_method_clause";
inline constexpr std::string_view DELETE_METHOD_CLAUSE           = "delete_method_clause";
inline constexpr std::string_view IDENTIFIER                     = "identifier";
inline constexpr std::string_view FIELD_IDENTIFIER               = "field_identifier";
inline constexpr std::string_view DESTRUCTOR_NAME                = "destructor_name";
inline constexpr std::string_view TEMPLATE_FUNCTION              = "template_function";
inline constexpr std::string_view OPERATOR_CAST                  = "operator_cast";

//////////////////////////////////////////////////////////////////////////////
// Literals, comments and preprocessor.
//////////////////////////////////////////////////////////////////////////////

inline constexpr std::string_view COMMENT            = "comment";
inline constexpr std::string_view STRING_LITERAL     = "string_literal";
inline constexpr std::string_view RAW_STRING_LITERAL = "raw_string_literal";
inline constexpr std::string_view CHAR_LITERAL       = "char_literal";
inline constexpr std::string_view STRING_CONTENT     = "string_content";
inline constexpr std::string_view RAW_STRING_CONTENT = "raw_string_content";
inline constexpr std::string_view SYSTEM_LIB_STRING  = "system_lib_string";

inline constexpr std::string_view PREPROC_ARG    = "preproc_arg";
inline constexpr std::string_view PREPROC_PREFIX = "preproc";

// Prefixes, not exact types: #ifdef/#ifndef share "preproc_if".
inline constexpr std::string_view PREPROC_IF   = "preproc_if";
inline constexpr std::string_view PREPROC_ELSE = "preproc_else";
inline constexpr std::string_view PREPROC_ELIF = "preproc_elif";

//////////////////////////////////////////////////////////////////////////////
// Keywords and access specifiers.
//////////////////////////////////////////////////////////////////////////////

inline constexpr std::string_view PUBLIC    = "public";
inline constexpr std::string_view PRIVATE   = "private";
inline constexpr std::string_view PROTECTED = "protected";

inline constexpr std::string_view ELSE_KEYWORD  = "else";
inline constexpr std::string_view CATCH_KEYWORD = "catch";
inline constexpr std::string_view WHILE_KEYWORD = "while";

//////////////////////////////////////////////////////////////////////////////
// Tokens and punctuation.
//////////////////////////////////////////////////////////////////////////////

inline constexpr std::string_view STAR    = "*";
inline constexpr std::string_view AMP     = "&";
inline constexpr std::string_view AMP_AMP = "&&";

inline constexpr std::string_view COMMA       = ",";
inline constexpr std::string_view SEMICOLON   = ";";
inline constexpr std::string_view OPEN_PAREN  = "(";
inline constexpr std::string_view CLOSE_PAREN = ")";
inline constexpr std::string_view OPEN_BRACE  = "{";
inline constexpr std::string_view CLOSE_BRACE = "}";
inline constexpr std::string_view OPEN_BRACKET  = "[";
inline constexpr std::string_view CLOSE_BRACKET = "]";

inline constexpr std::string_view DOT      = ".";
inline constexpr std::string_view ARROW    = "->";
inline constexpr std::string_view SCOPE    = "::";
inline constexpr std::string_view LESS     = "<";
inline constexpr std::string_view GREATER  = ">";
inline constexpr std::string_view EQUAL    = "=";
inline constexpr std::string_view QUESTION = "?";
inline constexpr std::string_view COLON    = ":";

//////////////////////////////////////////////////////////////////////////////
// Classification.
//////////////////////////////////////////////////////////////////////////////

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
