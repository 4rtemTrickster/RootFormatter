#include "IndentSpans.h"

#include <cstdint>
#include <string_view>
#include <vector>

#include "tree_sitter/api.h"

#include "TS/SpanSet.h"
#include "TS/Types.h"

namespace IndentDetail
{

namespace
{

using TS::ByteSpan;
using TS::SpanSet;

// tree-sitter node types.
constexpr const char* COMPOUND_STATEMENT     = "compound_statement";
constexpr const char* FIELD_DECLARATION_LIST = "field_declaration_list";
constexpr const char* DECLARATION_LIST       = "declaration_list";
constexpr const char* ENUMERATOR_LIST        = "enumerator_list";
constexpr const char* CASE_STATEMENT         = "case_statement";

constexpr const char* ARGUMENT_LIST            = "argument_list";
constexpr const char* PARAMETER_LIST           = "parameter_list";
constexpr const char* PARENTHESIZED_EXPRESSION = "parenthesized_expression";
constexpr const char* CONDITION_CLAUSE         = "condition_clause";
constexpr const char* INITIALIZER_LIST         = "initializer_list";
constexpr const char* FIELD_INITIALIZER_LIST   = "field_initializer_list";
constexpr const char* CONDITIONAL_EXPRESSION   = "conditional_expression";

constexpr const char* IF_STATEMENT    = "if_statement";
constexpr const char* FOR_STATEMENT   = "for_statement";
constexpr const char* WHILE_STATEMENT = "while_statement";
constexpr const char* DO_STATEMENT    = "do_statement";
constexpr const char* FOR_RANGE_LOOP  = "for_range_loop";
constexpr const char* ELSE_CLAUSE     = "else_clause";

constexpr const char* COMMENT            = "comment";
constexpr const char* STRING_LITERAL     = "string_literal";
constexpr const char* RAW_STRING_LITERAL = "raw_string_literal";
constexpr const char* CHAR_LITERAL       = "char_literal";
constexpr const char* STRING_CONTENT     = "string_content";
constexpr const char* RAW_STRING_CONTENT = "raw_string_content";
constexpr const char* PREPROC_ARG        = "preproc_arg";

constexpr const char* ACCESS_SPECIFIER = "access_specifier";
constexpr const char* PUBLIC           = "public";
constexpr const char* PRIVATE          = "private";
constexpr const char* PROTECTED        = "protected";

constexpr const char* NAMESPACE_DEFINITION = "namespace_definition";

// tree-sitter field names.
constexpr const char* CONSEQUENCE_FIELD = "consequence";
constexpr const char* ALTERNATIVE_FIELD = "alternative";
constexpr const char* BODY_FIELD        = "body";

TSNode child_by_field_name(const TSNode node, const char* field_name)
{
    const uint32_t field_name_length = static_cast<uint32_t>(std::string_view(field_name).size());

    return ts_node_child_by_field_name(node, field_name, field_name_length);
}

bool is_block_node(const std::string_view type)
{
    return type == COMPOUND_STATEMENT
        || type == FIELD_DECLARATION_LIST
        || type == DECLARATION_LIST
        || type == ENUMERATOR_LIST
        ;
}

// Tokens whose content the formatter must not change.
// string_content/raw_string_content appear separately only in
// unterminated literals (error recovery), but even then they must not change.
bool is_atomic_token(const std::string_view type)
{
    return type == COMMENT
        || type == STRING_LITERAL
        || type == RAW_STRING_LITERAL
        || type == CHAR_LITERAL
        || type == STRING_CONTENT
        || type == RAW_STRING_CONTENT
        ;
}

bool is_continuation_node(const std::string_view type)
{
    return type == ARGUMENT_LIST
        || type == PARAMETER_LIST
        || type == PARENTHESIZED_EXPRESSION
        || type == CONDITION_CLAUSE
        || type == INITIALIZER_LIST
        || type == FIELD_INITIALIZER_LIST
        || type == CONDITIONAL_EXPRESSION
        ;
}

// Unbraced if/for/while bodies also add one indent level.
void add_statement_body(const TSNode body, SpanSet& statement_spans)
{
    if (ts_node_is_null(body))
    {
        return;
    }

    if (std::string_view(ts_node_type(body)) == COMPOUND_STATEMENT)
    {
        return;
    }

    statement_spans.add({ts_node_start_byte(body), ts_node_end_byte(body)});
}

void collect_statement_body_spans(const TSNode node, SpanSet& statement_spans)
{
    const std::string_view type = ts_node_type(node);

    if (type == IF_STATEMENT)
    {
        add_statement_body(child_by_field_name(node, CONSEQUENCE_FIELD), statement_spans);

        const TSNode alternative = child_by_field_name(node, ALTERNATIVE_FIELD);

        if (!ts_node_is_null(alternative) && std::string_view(ts_node_type(alternative)) == ELSE_CLAUSE)
        {
            const uint32_t named_count = ts_node_named_child_count(alternative);
            for (uint32_t i = 0; i < named_count; ++i)
            {
                const TSNode child = ts_node_named_child(alternative, i);

                // else if: the nested if is traversed on its own, its body must not
                // get an extra level from else_clause.
                if (std::string_view(ts_node_type(child)) == IF_STATEMENT)
                {
                    continue;
                }

                add_statement_body(child, statement_spans);
            }
        }
        else
        {
            add_statement_body(alternative, statement_spans);
        }
    }
    else if (type == FOR_STATEMENT
          || type == WHILE_STATEMENT
          || type == DO_STATEMENT
          || type == FOR_RANGE_LOOP
    )
    {
        add_statement_body(child_by_field_name(node, BODY_FIELD), statement_spans);
    }
}

// case_statement as a block: the case label adds one body level, but a nested
// compound_statement inside case already adds its own. To avoid doubling,
// the case range is split around compound: the brace content gets
// exactly one level, the closing brace and following statements are correct.
void add_case_spans(const TSNode node, const ByteSpan span, SpanSet& block_spans)
{
    uint32_t cursor = span.start;

    const uint32_t child_count = ts_node_child_count(node);
    for (uint32_t i = 0; i < child_count; ++i)
    {
        const TSNode child = ts_node_child(node, i);

        if (std::string_view(ts_node_type(child)) != COMPOUND_STATEMENT)
        {
            continue;
        }

        const uint32_t child_start = ts_node_start_byte(child);

        if (cursor < child_start)
        {
            block_spans.add({cursor, child_start});
        }

        cursor = ts_node_end_byte(child);
    }

    if (cursor < span.end)
    {
        block_spans.add({cursor, span.end});
    }
}

// Access specifiers (public:/private:/protected:) add no extra indent
// level to the class body. Collected into a SpanSet upfront: per-line node
// lookup descends from the root and makes the pass quadratic.
void collect_access_specifier_spans(const TSNode node, SpanSet& access_specifier_spans)
{
    const std::string_view type = ts_node_type(node);

    if (type == ACCESS_SPECIFIER || type == PUBLIC || type == PRIVATE || type == PROTECTED)
    {
        access_specifier_spans.add({ts_node_start_byte(node), ts_node_end_byte(node)});
    }
}

}  // namespace

void collect_spans
(
      const TSNode root
    , SpanSet&     block_spans
    , SpanSet&     statement_spans
    , SpanSet&     continuation_spans
    , SpanSet&     atomic_token_spans
    , SpanSet&     preproc_arg_spans
    , SpanSet&     namespace_spans
    , SpanSet&     access_specifier_spans
)
{
    // Explicit stack instead of recursion: deeply nested input must not crash
    // the process with a stack overflow.
    std::vector<TSNode> pending{root};

    while (!pending.empty())
    {
        const TSNode node = pending.back();
        pending.pop_back();

        if (ts_node_is_null(node)) { continue; }

        const std::string_view type = ts_node_type(node);
        const ByteSpan span{ts_node_start_byte(node), ts_node_end_byte(node)};

        if (is_atomic_token(type))
        {
            atomic_token_spans.add(span);
        }

        if (type == PREPROC_ARG)
        {
            preproc_arg_spans.add(span);
        }

        if (type == CASE_STATEMENT)
        {
            add_case_spans(node, span, block_spans);
        }
        else if (is_block_node(type))
        {
            block_spans.add(span);
        }
        else if (is_continuation_node(type))
        {
            continuation_spans.add(span);
        }

        if (type == NAMESPACE_DEFINITION)
        {
            namespace_spans.add(span);
        }

        collect_access_specifier_spans(node, access_specifier_spans);
        collect_statement_body_spans(node, statement_spans);

        const uint32_t child_count = ts_node_child_count(node);
        for (uint32_t i = 0; i < child_count; ++i)
        {
            pending.push_back(ts_node_child(node, i));
        }
    }
}

}  // namespace IndentDetail
