#include "BracketSpacing.h"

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

// A comma (and, next to round parentheses, a semicolon) hugs the bracket:
// its own pass owns the gap, so padding next to it would fight that pass
// (and break idempotency). The check looks at the source text: error
// recovery may wrap the delimiter in an ERROR node, so the token type is
// not reliable.
bool is_hugging_delimiter(const char ch, const bool semicolon_hugs)
{
    return ch == ',' || (semicolon_hugs && ch == ';');
}

bool hugging_delimiter_before(const std::string& source, std::size_t position, const bool semicolon_hugs)
{
    while (position > 0 && is_gap_space(source[position - 1]))
    {
        --position;
    }

    return position > 0 && is_hugging_delimiter(source[position - 1], semicolon_hugs);
}

bool hugging_delimiter_after(const std::string& source, std::size_t position, const bool semicolon_hugs)
{
    while (position < source.size() && is_gap_space(source[position]))
    {
        ++position;
    }

    return position < source.size() && is_hugging_delimiter(source[position], semicolon_hugs);
}

// Pads or collapses the gaps right inside one bracket pair of the node:
// f( a ) <-> f(a), { a } <-> {a}, < a > <-> <a>.
// Empty pairs are governed by a separate setting.
void collect_pair_edits
(
      const std::string& source
    , const TSNode node
    , const std::string_view open_type
    , const std::string_view close_type
    , const std::optional<bool> inside
    , const std::optional<bool> inside_empty
    , const bool semicolon_hugs
    , const bool merge_template_closers
    , const SpanSet& skip_spans
    , std::vector<Edit>& edits
)
{
    const uint32_t child_count = ts_node_child_count(node);
    for (uint32_t i = 0; i < child_count; ++i)
    {
        const TSNode child = ts_node_child(node, i);

        if (ts_node_is_named(child) || ts_node_is_missing(child))
        {
            continue;
        }

        const std::string_view child_type = ts_node_type(child);

        if (child_type == open_type)
        {
            const TSNode next = ts_node_next_sibling(child);
            if (!ts_node_is_null(next) && !ts_node_is_missing(next) && inside
                && std::string_view(ts_node_type(next)) != close_type
                && !hugging_delimiter_after(source, ts_node_end_byte(child), semicolon_hugs))
            {
                add_gap_edit(source, ts_node_end_byte(child), ts_node_start_byte(next), *inside, skip_spans, edits);
            }
        }
        else if (child_type == close_type)
        {
            const TSNode previous = ts_node_prev_sibling(child);
            if (ts_node_is_null(previous) || ts_node_is_missing(previous))
            {
                continue;
            }

            // For an empty pair the gap is handled here, once.
            const bool empty = std::string_view(ts_node_type(previous)) == open_type;

            if (!empty && hugging_delimiter_before(source, ts_node_start_byte(child), semicolon_hugs))
            {
                continue;
            }

            const std::optional<bool> want = empty ? inside_empty : inside;

            if (want)
            {
                add_gap_edit(source, ts_node_end_byte(previous), ts_node_start_byte(child), *want, skip_spans, edits, merge_template_closers);
            }
        }
    }
}

// Normalizes the gap between a template name (or the 'template' keyword) and
// the opening '<' of one template list: vector <int> <-> vector<int>,
// template <typename T> <-> template<typename T>.
void collect_template_list_prefix_edit
(
      const std::string& source
    , const TSNode list
    , const bool want_space
    , const SpanSet& skip_spans
    , std::vector<Edit>& edits
)
{
    const uint32_t child_count = ts_node_child_count(list);
    for (uint32_t i = 0; i < child_count; ++i)
    {
        const TSNode open = ts_node_child(list, i);

        if (ts_node_is_named(open) || ts_node_is_missing(open)
            || std::string_view(ts_node_type(open)) != TS::LESS)
        {
            continue;
        }

        add_prefix_gap_edit(source, ts_node_start_byte(open), want_space, skip_spans, edits);

        // '<' opens the list exactly once: the remaining angle brackets
        // belong to the inside pass.
        break;
    }
}

}  // namespace

void collect_bracket_edits
(
      const std::string& source
    , const TSNode root
    , const BracketRule& rule
    , const SpanSet& skip_spans
    , std::vector<Edit>& edits
)
{
    if (!rule.inside && !rule.inside_empty)
    {
        return;
    }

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

        switch (rule.kind)
        {
        case BracketKind::Paren:
            // The parens of operator() belong to the operator name: do not touch.
            if (type != TS::OPERATOR_NAME)
            {
                collect_pair_edits(source, node, TS::OPEN_PAREN, TS::CLOSE_PAREN, rule.inside, rule.inside_empty, true, false, skip_spans, edits);
            }
            break;
        case BracketKind::Brace:
            collect_pair_edits(source, node, TS::OPEN_BRACE, TS::CLOSE_BRACE, rule.inside, rule.inside_empty, false, false, skip_spans, edits);
            break;
        case BracketKind::Angle:
            // Only template lists: '<' and '>' of comparisons and of
            // operator< are left to the operator pass.
            if (type == TS::TEMPLATE_ARGUMENT_LIST || type == TS::TEMPLATE_PARAMETER_LIST)
            {
                collect_pair_edits(source, node, TS::LESS, TS::GREATER, rule.inside, rule.inside_empty, true, true, skip_spans, edits);
            }
            break;
        }

        const uint32_t child_count = ts_node_child_count(node);
        for (uint32_t i = 0; i < child_count; ++i)
        {
            pending.push_back(ts_node_child(node, i));
        }
    }
}

void collect_template_prefix_edits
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

        if (type == TS::TEMPLATE_ARGUMENT_LIST || type == TS::TEMPLATE_PARAMETER_LIST)
        {
            collect_template_list_prefix_edit(source, node, want_space, skip_spans, edits);
        }

        const uint32_t child_count = ts_node_child_count(node);
        for (uint32_t i = 0; i < child_count; ++i)
        {
            pending.push_back(ts_node_child(node, i));
        }
    }
}

}  // namespace SpacingDetail
