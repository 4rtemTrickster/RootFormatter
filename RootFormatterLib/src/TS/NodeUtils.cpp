#include "NodeUtils.h"

#include <string_view>

namespace
{

constexpr const char* PREPROC_ARG = "preproc_arg";

}  // namespace

namespace TS
{

TSNode find_node_at(TSNode node, const uint32_t position)
{
    while (!ts_node_is_null(node))
    {
        TSNode next{};
        uint32_t lo = 0;
        uint32_t hi = ts_node_child_count(node);

        // Дети tree-sitter упорядочены по позиции: бинарный поиск вместо линейного.
        while (lo < hi)
        {
            const uint32_t mid = lo + (hi - lo) / 2;
            const TSNode child = ts_node_child(node, mid);
            const uint32_t child_start = ts_node_start_byte(child);
            const uint32_t child_end = ts_node_end_byte(child);

            if (child_end <= position)
            {
                lo = mid + 1;
            }
            else if (child_start > position)
            {
                hi = mid;
            }
            else
            {
                next = child;
                break;
            }
        }

        if (ts_node_is_null(next))
        {
            return node;
        }

        node = next;
    }

    return node;
}

bool is_inside_preproc_arg(TSNode node)
{
    for (; !ts_node_is_null(node); node = ts_node_parent(node))
    {
        if (std::string_view(ts_node_type(node)) == PREPROC_ARG)
        {
            return true;
        }
    }

    return false;
}

}  // namespace TS
