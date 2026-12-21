#include "KeywordParenSpacing.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "tree_sitter/api.h"

namespace SpacingDetail
{

namespace
{

// Position of '(' in a control statement header: a direct child
// (for, catch) or the first token of condition_clause / parenthesized_expression
// (if, while, switch, do-while).
std::optional<std::size_t> find_header_open_paren(const TSNode node)
{
    const uint32_t child_count = ts_node_child_count(node);
    for (uint32_t i = 0; i < child_count; ++i)
    {
        const TSNode child = ts_node_child(node, i);
        const std::string_view type = ts_node_type(child);

        if (!ts_node_is_named(child))
        {
            if (type == OPEN_PAREN)
            {
                return ts_node_start_byte(child);
            }

            continue;
        }

        if (type != CONDITION_CLAUSE && type != PARENTHESIZED_EXPRESSION && type != PARAMETER_LIST)
        {
            continue;
        }

        const uint32_t inner_count = ts_node_child_count(child);
        for (uint32_t j = 0; j < inner_count; ++j)
        {
            const TSNode inner = ts_node_child(child, j);

            if (!ts_node_is_named(inner) && std::string_view(ts_node_type(inner)) == OPEN_PAREN)
            {
                return ts_node_start_byte(inner);
            }
        }
    }

    return std::nullopt;
}

bool is_keyword_paren_node(const std::string_view type)
{
    return type == IF_STATEMENT
        || type == FOR_STATEMENT
        || type == FOR_RANGE_LOOP
        || type == WHILE_STATEMENT
        || type == SWITCH_STATEMENT
        || type == DO_STATEMENT
        || type == CATCH_CLAUSE
        ;
}

}  // namespace

void collect_keyword_paren_edits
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

        if (is_keyword_paren_node(type))
        {
            const std::optional<std::size_t> open = find_header_open_paren(node);

            if (open)
            {
                add_prefix_gap_edit(source, *open, want_space, skip_spans, edits);
            }
        }

        const uint32_t child_count = ts_node_child_count(node);
        for (uint32_t i = 0; i < child_count; ++i)
        {
            pending.push_back(ts_node_child(node, i));
        }
    }
}

}  // namespace SpacingDetail
