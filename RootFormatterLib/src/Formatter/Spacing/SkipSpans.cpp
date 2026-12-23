#include "SkipSpans.h"

#include <cstddef>
#include <cstdint>
#include <string_view>
#include <vector>

#include "tree_sitter/api.h"

#include "SpacingCommon.h"

namespace SpacingDetail
{

namespace
{

// Preprocessor directive lines in [begin, end): a line with '#' as the first
// non-space character, plus continuations ending with '\'.
void add_directive_line_spans
(
      const std::string_view source
    , const uint32_t begin
    , const uint32_t end
    , SpanSet& skip_spans
)
{
    std::size_t line_start = begin;
    bool in_directive = false;

    while (line_start < end)
    {
        std::size_t line_end = source.find('\n', line_start);
        if (line_end == std::string_view::npos || line_end > end)
        {
            line_end = end;
        }

        const std::string_view line = source.substr(line_start, line_end - line_start);
        const std::size_t first = line.find_first_not_of(" \t");

        const bool directive = in_directive || (first != std::string_view::npos && line[first] == '#');
        const bool continues = !line.empty() && line.back() == '\\';

        if (directive)
        {
            skip_spans.add({static_cast<uint32_t>(line_start), static_cast<uint32_t>(line_end)});
        }

        in_directive = directive && continues;

        if (line_end == end)
        {
            break;
        }

        line_start = line_end + 1;
    }
}

}  // namespace

void collect_skip_spans(const std::string_view source, const TSNode root, SpanSet& skip_spans)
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
            skip_spans.add({ts_node_start_byte(node), ts_node_end_byte(node)});
            continue;
        }

        if (is_preproc_container(type))
        {
            add_directive_line_spans(source, ts_node_start_byte(node), ts_node_end_byte(node), skip_spans);
        }

        const uint32_t child_count = ts_node_child_count(node);
        for (uint32_t i = 0; i < child_count; ++i)
        {
            pending.push_back(ts_node_child(node, i));
        }
    }

    skip_spans.finalize();
}

}  // namespace SpacingDetail
