#include "IndentSpans.h"

#include <cstdint>
#include <string_view>
#include <vector>

#include "tree_sitter/api.h"

#include "TS/NodeTypes.h"
#include "TS/SpanSet.h"
#include "TS/Types.h"

namespace IndentDetail
{

namespace
{

using TS::ByteSpan;
using TS::SpanSet;

TSNode child_by_field_name(const TSNode node, const std::string_view field_name)
{
    return ts_node_child_by_field_name(node, field_name.data(), static_cast<uint32_t>(field_name.size()));
}

bool is_continuation_node(const std::string_view type)
{
    return type == TS::ARGUMENT_LIST
        || type == TS::PARAMETER_LIST
        || type == TS::PARENTHESIZED_EXPRESSION
        || type == TS::CONDITION_CLAUSE
        || type == TS::INITIALIZER_LIST
        || type == TS::FIELD_INITIALIZER_LIST
        || type == TS::CONDITIONAL_EXPRESSION
        ;
}

// Unbraced if/for/while bodies also add one indent level.
void add_statement_body(const TSNode body, SpanSet& statement_spans)
{
    if (ts_node_is_null(body))
    {
        return;
    }

    if (std::string_view(ts_node_type(body)) == TS::COMPOUND_STATEMENT)
    {
        return;
    }

    statement_spans.add({ts_node_start_byte(body), ts_node_end_byte(body)});
}

void collect_statement_body_spans(const TSNode node, SpanSet& statement_spans)
{
    const std::string_view type = ts_node_type(node);

    if (type == TS::IF_STATEMENT)
    {
        add_statement_body(child_by_field_name(node, TS::CONSEQUENCE_FIELD), statement_spans);

        const TSNode alternative = child_by_field_name(node, TS::ALTERNATIVE_FIELD);

        if (!ts_node_is_null(alternative) && std::string_view(ts_node_type(alternative)) == TS::ELSE_CLAUSE)
        {
            const uint32_t named_count = ts_node_named_child_count(alternative);
            for (uint32_t i = 0; i < named_count; ++i)
            {
                const TSNode child = ts_node_named_child(alternative, i);

                // else if: the nested if is traversed on its own, its body must not
                // get an extra level from else_clause.
                if (std::string_view(ts_node_type(child)) == TS::IF_STATEMENT)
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
    else if (type == TS::FOR_STATEMENT
          || type == TS::WHILE_STATEMENT
          || type == TS::DO_STATEMENT
          || type == TS::FOR_RANGE_LOOP
    )
    {
        add_statement_body(child_by_field_name(node, TS::BODY_FIELD), statement_spans);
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

        if (std::string_view(ts_node_type(child)) != TS::COMPOUND_STATEMENT)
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

    if (type == TS::ACCESS_SPECIFIER || type == TS::PUBLIC || type == TS::PRIVATE || type == TS::PROTECTED)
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

        if (TS::is_atomic_token(type))
        {
            atomic_token_spans.add(span);
        }

        if (type == TS::PREPROC_ARG)
        {
            preproc_arg_spans.add(span);
        }

        if (type == TS::CASE_STATEMENT)
        {
            add_case_spans(node, span, block_spans);
        }
        else if (TS::is_block_node(type))
        {
            block_spans.add(span);
        }
        else if (is_continuation_node(type))
        {
            continuation_spans.add(span);
        }

        if (type == TS::NAMESPACE_DEFINITION)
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

void collect_atomic_token_spans(const TSNode root, SpanSet& atomic_token_spans)
{
    std::vector<TSNode> pending{root};

    while (!pending.empty())
    {
        const TSNode node = pending.back();
        pending.pop_back();

        if (ts_node_is_null(node))
        {
            continue;
        }

        if (TS::is_atomic_token(ts_node_type(node)))
        {
            atomic_token_spans.add({ts_node_start_byte(node), ts_node_end_byte(node)});
        }

        const uint32_t child_count = ts_node_child_count(node);
        for (uint32_t i = 0; i < child_count; ++i)
        {
            pending.push_back(ts_node_child(node, i));
        }
    }
}

}  // namespace IndentDetail
