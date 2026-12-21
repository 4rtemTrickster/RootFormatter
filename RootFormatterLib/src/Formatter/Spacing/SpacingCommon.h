#pragma once

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

#include "tree_sitter/api.h"

#include "Formatter/TextEdits.h"
#include "TS/SpanSet.h"

/**
 * @brief Internal helpers shared by the spacing passes.
 */
namespace SpacingDetail
{

using TS::SpanSet;
using TextEdits::Edit;

//////////////////////////////////////////////////////////////////////////////
// tree-sitter node types.
//////////////////////////////////////////////////////////////////////////////

inline constexpr const char* COMMENT            = "comment";
inline constexpr const char* STRING_LITERAL     = "string_literal";
inline constexpr const char* RAW_STRING_LITERAL = "raw_string_literal";
inline constexpr const char* CHAR_LITERAL       = "char_literal";
inline constexpr const char* STRING_CONTENT     = "string_content";
inline constexpr const char* RAW_STRING_CONTENT = "raw_string_content";
inline constexpr const char* SYSTEM_LIB_STRING  = "system_lib_string";

inline constexpr const char* BINARY_EXPRESSION              = "binary_expression";
inline constexpr const char* ASSIGNMENT_EXPRESSION          = "assignment_expression";
inline constexpr const char* CONDITIONAL_EXPRESSION         = "conditional_expression";
inline constexpr const char* OPTIONAL_PARAMETER_DECLARATION = "optional_parameter_declaration";
inline constexpr const char* INIT_DECLARATOR                = "init_declarator";
inline constexpr const char* ENUMERATOR                     = "enumerator";

inline constexpr const char* UNARY_EXPRESSION   = "unary_expression";
inline constexpr const char* POINTER_EXPRESSION = "pointer_expression";
inline constexpr const char* UPDATE_EXPRESSION  = "update_expression";

inline constexpr const char* FIELD_EXPRESSION     = "field_expression";
inline constexpr const char* QUALIFIED_IDENTIFIER = "qualified_identifier";

inline constexpr const char* FOR_STATEMENT            = "for_statement";
inline constexpr const char* FOR_RANGE_LOOP           = "for_range_loop";
inline constexpr const char* IF_STATEMENT             = "if_statement";
inline constexpr const char* WHILE_STATEMENT          = "while_statement";
inline constexpr const char* SWITCH_STATEMENT         = "switch_statement";
inline constexpr const char* DO_STATEMENT             = "do_statement";
inline constexpr const char* CATCH_CLAUSE             = "catch_clause";
inline constexpr const char* CONDITION_CLAUSE         = "condition_clause";
inline constexpr const char* PARENTHESIZED_EXPRESSION = "parenthesized_expression";
inline constexpr const char* PARAMETER_LIST           = "parameter_list";
inline constexpr const char* OPERATOR_NAME            = "operator_name";

inline constexpr const char* PARAMETER_DECLARATION          = "parameter_declaration";
inline constexpr const char* VARIADIC_PARAMETER_DECLARATION = "variadic_parameter_declaration";
inline constexpr const char* FUNCTION_DECLARATOR            = "function_declarator";
inline constexpr const char* ABSTRACT_FUNCTION_DECLARATOR   = "abstract_function_declarator";
inline constexpr const char* TRAILING_RETURN_TYPE           = "trailing_return_type";
inline constexpr const char* TYPE_DESCRIPTOR                = "type_descriptor";
inline constexpr const char* COMPOUND_STATEMENT             = "compound_statement";
inline constexpr const char* FUNCTION_DEFINITION            = "function_definition";
inline constexpr const char* CAST_EXPRESSION                = "cast_expression";
inline constexpr const char* SIZEOF_EXPRESSION              = "sizeof_expression";
inline constexpr const char* NEW_EXPRESSION                 = "new_expression";
inline constexpr const char* ALIAS_DECLARATION              = "alias_declaration";
inline constexpr const char* TYPE_DEFINITION                = "type_definition";
inline constexpr const char* DECLARATION                    = "declaration";
inline constexpr const char* FIELD_DECLARATION              = "field_declaration";

inline constexpr const char* POINTER_DECLARATOR            = "pointer_declarator";
inline constexpr const char* REFERENCE_DECLARATOR          = "reference_declarator";
inline constexpr const char* ABSTRACT_POINTER_DECLARATOR   = "abstract_pointer_declarator";
inline constexpr const char* ABSTRACT_REFERENCE_DECLARATOR = "abstract_reference_declarator";

inline constexpr const char* STAR    = "*";
inline constexpr const char* AMP     = "&";
inline constexpr const char* AMP_AMP = "&&";

inline constexpr const char* COMMA       = ",";
inline constexpr const char* OPEN_PAREN  = "(";
inline constexpr const char* CLOSE_PAREN = ")";
inline constexpr const char* OPEN_BRACE  = "{";
inline constexpr const char* CLOSE_BRACE = "}";

inline constexpr const char* TEMPLATE_ARGUMENT_LIST  = "template_argument_list";
inline constexpr const char* TEMPLATE_PARAMETER_LIST = "template_parameter_list";

inline constexpr const char* DOT     = ".";
inline constexpr const char* ARROW   = "->";
inline constexpr const char* SCOPE   = "::";
inline constexpr const char* LESS    = "<";
inline constexpr const char* GREATER = ">";

//////////////////////////////////////////////////////////////////////////////
// Token classification.
//////////////////////////////////////////////////////////////////////////////

bool is_preproc_node(std::string_view type);

// Container directives (#if/#ifdef/#else/#elif...): their body is regular code
// that gets formatted. Only the directive lines themselves are skipped.
bool is_preproc_container(std::string_view type);

// Tokens whose content the formatter must not change.
bool is_atomic_token(std::string_view type);

bool is_gap_space(char ch);

bool is_identifier_char(char ch);

//////////////////////////////////////////////////////////////////////////////
// Gap edits.
//////////////////////////////////////////////////////////////////////////////

// Adds an edit for the gap [begin, end): exactly one space or nothing.
// Text that already matches the target gets no edit.
// merge_template_closers permits joining '>' + '>' inside template angle
// brackets: tree-sitter-cpp lexes ">>" there as two closing '>' tokens,
// and C++11 and later accept it.
void add_gap_edit
(
      const std::string& source
    , std::size_t begin
    , std::size_t end
    , bool want_space
    , const SpanSet& skip_spans
    , std::vector<Edit>& edits
    , bool merge_template_closers = false
);

// Normalizes the gap right before the token at open_position. Only the space
// next to the name is changed: if a comment sits in between (the character
// before the gap is not part of a name), the gap after it is left alone.
void add_prefix_gap_edit
(
      const std::string& source
    , std::size_t open_position
    , bool want_space
    , const SpanSet& skip_spans
    , std::vector<Edit>& edits
);

// Normalizes gaps around a single operator.
// Angle brackets keep a space when compacting: a < b > c must not
// turn into the potentially ambiguous a<b>c.
void add_operator_gap_edits
(
      const std::string& source
    , TSNode op
    , bool want_space
    , const SpanSet& skip_spans
    , std::vector<Edit>& edits
);

}  // namespace SpacingDetail
