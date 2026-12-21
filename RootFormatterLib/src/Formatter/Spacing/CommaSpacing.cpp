#include "CommaSpacing.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "tree_sitter/api.h"

#include "TS/NodeUtils.h"

namespace SpacingDetail
{

namespace
{

bool is_closing_token(const std::string_view type)
{
    return type == ")" || type == "]" || type == "}";
}

bool is_block_node(const std::string_view type)
{
    return type == "compound_statement"
        || type == "field_declaration_list"
        || type == "declaration_list"
        || type == "enumerator_list"
        ;
}

// A semicolon belongs to the for header, not to a nested construct
// (e.g. a lambda body in the header): walk up from the token to for_statement.
bool is_header_separator(const TSNode for_node, const uint32_t position)
{
    for (TSNode node = TS::find_node_at(for_node, position); !ts_node_is_null(node); node = ts_node_parent(node))
    {
        if (ts_node_eq(node, for_node))
        {
            return true;
        }

        if (is_block_node(ts_node_type(node)))
        {
            return false;
        }
    }

    return false;
}

void collect_for_semicolon_edits
(
      const std::string& source
    , TSNode node
    , bool want_space
    , const SpanSet& skip_spans
    , std::vector<Edit>& edits
);

}  // namespace

void collect_comma_edits
(
      const std::string& source
    , const TSNode root
    , const bool want_space
    , const SpanSet& skip_spans
    , std::vector<Edit>& edits
)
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

        const std::string_view type = ts_node_type(node);

        if (is_atomic_token(type) || (is_preproc_node(type) && !is_preproc_container(type)))
        {
            continue;
        }

        if (type == FOR_STATEMENT)
        {
            collect_for_semicolon_edits(source, node, want_space, skip_spans, edits);
        }

        // operator, contains a comma as part of its name: do not touch.
        const bool inside_operator_name = type == OPERATOR_NAME;

        const uint32_t child_count = ts_node_child_count(node);
        for (uint32_t i = 0; i < child_count; ++i)
        {
            const TSNode child = ts_node_child(node, i);

            if (ts_node_is_named(child) || inside_operator_name)
            {
                continue;
            }

            if (std::string_view(ts_node_type(child)) != COMMA)
            {
                continue;
            }

            const TSNode previous = ts_node_prev_sibling(child);
            if (!ts_node_is_null(previous))
            {
                add_gap_edit(source, ts_node_end_byte(previous), ts_node_start_byte(child), false, skip_spans, edits);
            }

            const TSNode next = ts_node_next_sibling(child);
            if (!ts_node_is_null(next))
            {
                const bool space = want_space && !is_closing_token(ts_node_type(next));
                add_gap_edit(source, ts_node_end_byte(child), ts_node_start_byte(next), space, skip_spans, edits);
            }
        }

        const uint32_t named_count = ts_node_named_child_count(node);
        for (uint32_t i = 0; i < named_count; ++i)
        {
            pending.push_back(ts_node_named_child(node, i));
        }
    }
}

namespace
{

// For header semicolons: a space after (unless followed by ';' or ')'),
// nothing before. The header is bounded by the for_statement parens.
void collect_for_semicolon_edits
(
      const std::string& source
    , const TSNode node
    , const bool want_space
    , const SpanSet& skip_spans
    , std::vector<Edit>& edits
)
{
    std::optional<std::size_t> header_begin;
    std::optional<std::size_t> header_end;

    const uint32_t child_count = ts_node_child_count(node);
    for (uint32_t i = 0; i < child_count; ++i)
    {
        const TSNode child = ts_node_child(node, i);
        if (ts_node_is_named(child))
        {
            continue;
        }

        const std::string_view type = ts_node_type(child);

        if (!header_begin && type == OPEN_PAREN)
        {
            header_begin = ts_node_end_byte(child);
        }
        else if (header_begin && type == CLOSE_PAREN)
        {
            header_end = ts_node_start_byte(child);
        }
    }

    if (!header_begin || !header_end || *header_begin >= *header_end)
    {
        return;
    }

    for (std::size_t position = *header_begin; position < *header_end; ++position)
    {
        if (source[position] != ';')
        {
            continue;
        }

        if (skip_spans.count_containing(static_cast<std::uint32_t>(position)) > 0)
        {
            continue;
        }

        if (!is_header_separator(node, static_cast<std::uint32_t>(position)))
        {
            continue;
        }

        std::size_t begin = position;
        while (begin > *header_begin && is_gap_space(source[begin - 1]))
        {
            --begin;
        }
        add_gap_edit(source, begin, position, false, skip_spans, edits);

        std::size_t end = position + 1;
        while (end < *header_end && is_gap_space(source[end]))
        {
            ++end;
        }

        const char next = end < source.size() ? source[end] : '\0';
        const bool closer = next == ';' || next == ')' || next == '}';
        add_gap_edit(source, position + 1, end, want_space && !closer, skip_spans, edits);
    }
}

}  // namespace

}  // namespace SpacingDetail
