#include "OperatorSpacing.h"

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "tree_sitter/api.h"

namespace SpacingDetail
{

namespace
{

bool is_operator_node(const std::string_view type)
{
    return type == TS::BINARY_EXPRESSION
        || type == TS::ASSIGNMENT_EXPRESSION
        || type == TS::CONDITIONAL_EXPRESSION
        || type == TS::OPTIONAL_PARAMETER_DECLARATION
        || type == TS::INIT_DECLARATOR
        || type == TS::ENUMERATOR
        ;
}

// The operator sticks to its operand: !x, -x, *p, &x, ++i, i--.
void collect_attached_operator_edits
(
      const std::string& source
    , const TSNode node
    , const SpanSet& skip_spans
    , std::vector<Edit>& edits
)
{
    const uint32_t child_count = ts_node_child_count(node);
    for (uint32_t i = 0; i < child_count; ++i)
    {
        const TSNode child = ts_node_child(node, i);

        if (ts_node_is_named(child))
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
            add_gap_edit(source, ts_node_end_byte(child), ts_node_start_byte(next), false, skip_spans, edits);
        }
    }
}

// Member access and scope without spaces: a.b, p->x, A::b.
void collect_member_access_edits
(
      const std::string& source
    , const TSNode node
    , const SpanSet& skip_spans
    , std::vector<Edit>& edits
)
{
    const uint32_t child_count = ts_node_child_count(node);
    for (uint32_t i = 0; i < child_count; ++i)
    {
        const TSNode child = ts_node_child(node, i);

        if (ts_node_is_named(child))
        {
            continue;
        }

        const std::string_view type = ts_node_type(child);
        if (type != TS::DOT && type != TS::ARROW && type != TS::SCOPE)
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
            add_gap_edit(source, ts_node_end_byte(child), ts_node_start_byte(next), false, skip_spans, edits);
        }
    }
}

}  // namespace

void collect_operator_edits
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

        if (is_operator_node(type))
        {
            const uint32_t child_count = ts_node_child_count(node);
            for (uint32_t i = 0; i < child_count; ++i)
            {
                const TSNode child = ts_node_child(node, i);

                if (!ts_node_is_named(child))
                {
                    add_operator_gap_edits(source, child, want_space, skip_spans, edits);
                }
            }
        }
        else if (type == TS::UNARY_EXPRESSION || type == TS::POINTER_EXPRESSION || type == TS::UPDATE_EXPRESSION)
        {
            collect_attached_operator_edits(source, node, skip_spans, edits);
        }
        else if (type == TS::FIELD_EXPRESSION || type == TS::QUALIFIED_IDENTIFIER)
        {
            collect_member_access_edits(source, node, skip_spans, edits);
        }

        const uint32_t child_count = ts_node_child_count(node);
        for (uint32_t i = 0; i < child_count; ++i)
        {
            pending.push_back(ts_node_child(node, i));
        }
    }
}

}  // namespace SpacingDetail
