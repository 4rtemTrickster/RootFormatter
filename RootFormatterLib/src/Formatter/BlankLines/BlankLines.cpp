#include "BlankLines.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <boost/range/algorithm/lower_bound.hpp>
#include <boost/range/algorithm/sort.hpp>
#include <boost/range/algorithm/upper_bound.hpp>

#include "BlankLineStructure.h"
#include "Formatter/TextEdits.h"
#include "TS/NodeTypes.h"
#include "TS/SpanSet.h"

namespace BlankLines
{

namespace
{

constexpr std::string_view BLANK_CHARS = " \t\r";
constexpr std::size_t NONE = static_cast<std::size_t>(-1);

struct FlatItem
{
    BlankLinesDetail::Item item;
    std::size_t first_line = 0;
    std::size_t last_line  = 0;
    /// Index in the flat list of the next item of the same region, or NONE.
    std::size_t next = NONE;
};

/// A line number attached to an item index: sparse, items are far fewer than lines.
struct ItemLine
{
    std::uint32_t line = 0;
    std::size_t item = 0;
};

/// Shared state of the edit collectors.
struct PassData
{
    const std::string& source;
    const Settings& settings;
    const std::vector<std::uint32_t>& line_starts;
    const BlankLinesDetail::Structure& structure;
    const std::vector<FlatItem>& items;
    const std::vector<ItemLine>& first_by_line;
    const std::vector<ItemLine>& last_by_line;
    std::vector<TextEdits::Edit>& edits;
};

std::optional<std::size_t> count_for
(
      const BlankLinesDetail::ItemKind kind
    , const bool is_next_item
    , const BlankLineCounts& counts
)
{
    using BlankLinesDetail::ItemKind;

    switch (kind)
    {
    case ItemKind::FunctionDefinition:           return counts.around_function_definitions;
    case ItemKind::SingleLineFunctionDefinition: return counts.around_single_line_function_definition;
    case ItemKind::FunctionDeclaration:          return counts.around_function_declarations;
    case ItemKind::TypeDefinition:               return counts.around_class_struct_enum_definition;
    case ItemKind::Namespace:                    return counts.around_namespaces;
    case ItemKind::AccessSpecifier:              return is_next_item ? counts.before_access_specifier : counts.after_access_specifier;
    case ItemKind::Other:                        return counts.around_other_definitions_and_declarations;
    }

    return counts.around_other_definitions_and_declarations;
}

std::size_t line_of(const std::vector<std::uint32_t>& line_starts, const std::size_t position)
{
    if (line_starts.empty())
    {
        return 0;
    }

    const auto it = boost::range::upper_bound
    (
          line_starts
        , static_cast<std::uint32_t>(position)
        , [](const std::uint32_t value, const std::uint32_t start) { return value < start; }
    );

    return it == line_starts.begin() ? 0 : static_cast<std::size_t>(it - line_starts.begin()) - 1;
}

/// End of a line: the '\n' position, or the end of the text (without a trailing '\n').
std::size_t line_end(const std::string& source_code, const std::vector<std::uint32_t>& line_starts, const std::size_t line_index)
{
    if (line_index + 1 < line_starts.size())
    {
        return static_cast<std::size_t>(line_starts[line_index + 1]) - 1;
    }

    if (source_code.empty() || line_index >= line_starts.size())
    {
        return 0;
    }

    return source_code.back() == '\n' ? source_code.size() - 1 : source_code.size();
}

std::string_view line_text
(
      const std::string& source_code
    , const std::vector<std::uint32_t>& line_starts
    , const std::size_t line_index
)
{
    const std::size_t start = static_cast<std::size_t>(line_starts[line_index]);
    const std::size_t end = line_end(source_code, line_starts, line_index);
    return std::string_view(source_code.data() + start, end - start);
}

std::vector<std::uint32_t> collect_line_starts(const std::string& source_code)
{
    std::vector<std::uint32_t> line_starts;

    for (std::size_t line_start = 0; line_start < source_code.size();)
    {
        line_starts.push_back(static_cast<std::uint32_t>(line_start));

        const std::size_t line_break = source_code.find('\n', line_start);
        if (std::string::npos == line_break || line_break + 1 == source_code.size())
        {
            break;
        }

        line_start = line_break + 1;
    }

    return line_starts;
}

std::vector<FlatItem> build_items
(
      const BlankLinesDetail::Structure& structure
    , const std::vector<std::uint32_t>& line_starts
)
{
    std::vector<FlatItem> items;

    for (const BlankLinesDetail::Region& region : structure.regions)
    {
        const std::size_t first = items.size();

        for (const BlankLinesDetail::Item& region_item : region.items)
        {
            // Error-recovery nodes can be empty: they carry no line.
            if (region_item.span.end <= region_item.span.start)
            {
                continue;
            }

            FlatItem flat;
            flat.item       = region_item;
            flat.first_line = line_of(line_starts, region_item.span.start);
            flat.last_line  = line_of(line_starts, region_item.span.end - 1);
            items.push_back(flat);
        }

        for (std::size_t index = first; index + 1 < items.size(); ++index)
        {
            items[index].next = index + 1;
        }
    }

    return items;
}

/// Items bounding each line: the one starting first and the one ending last.
void build_line_index
(
      const std::vector<FlatItem>& items
    , std::vector<ItemLine>& first_by_line
    , std::vector<ItemLine>& last_by_line
)
{
    first_by_line.reserve(items.size());
    last_by_line.reserve(items.size());

    for (std::size_t index = 0; index < items.size(); ++index)
    {
        first_by_line.push_back({static_cast<std::uint32_t>(items[index].first_line), index});
        last_by_line.push_back({static_cast<std::uint32_t>(items[index].last_line), index});
    }

    boost::range::sort(first_by_line, [&items](const ItemLine& lhs, const ItemLine& rhs)
    {
        if (lhs.line != rhs.line)
        {
            return lhs.line < rhs.line;
        }

        return items[lhs.item].item.span.start < items[rhs.item].item.span.start;
    });

    boost::range::sort(last_by_line, [&items](const ItemLine& lhs, const ItemLine& rhs)
    {
        if (lhs.line != rhs.line)
        {
            return lhs.line < rhs.line;
        }

        return items[lhs.item].item.span.end < items[rhs.item].item.span.end;
    });
}

/// The innermost block open at position decides whether the position is code.
/// Runs are visited left to right, so the open blocks are kept on a stack.
bool is_inside_code
(
      const std::vector<BlankLinesDetail::Block>& blocks
    , std::size_t& next_block
    , std::vector<BlankLinesDetail::Block>& open_blocks
    , const std::size_t position
)
{
    while (next_block < blocks.size() && blocks[next_block].span.start < position)
    {
        open_blocks.push_back(blocks[next_block]);
        ++next_block;
    }

    while (!open_blocks.empty() && open_blocks.back().span.end <= position)
    {
        open_blocks.pop_back();
    }

    return !open_blocks.empty() && open_blocks.back().is_code;
}

/// Whether a comment token starts on the line [begin, end).
bool has_comment_on_line(const TS::SpanSet& comment_spans, const std::size_t begin, const std::size_t end)
{
    if (comment_spans.count_covering(static_cast<uint32_t>(begin)) > 0)
    {
        return true;
    }

    if (begin == 0)
    {
        return false;
    }

    return comment_spans.contains_start_in(static_cast<uint32_t>(begin - 1), static_cast<uint32_t>(end));
}

bool boundary_line_has_comment(const PassData& data, const std::size_t line_index)
{
    return has_comment_on_line
    (
          data.structure.comment_spans
        , static_cast<std::size_t>(data.line_starts[line_index])
        , line_end(data.source, data.line_starts, line_index)
    );
}

std::size_t first_item_on_line(const std::vector<ItemLine>& first_by_line, const std::size_t line)
{
    const auto it = boost::range::lower_bound
    (
          first_by_line
        , static_cast<std::uint32_t>(line)
        , [](const ItemLine& entry, const std::uint32_t value) { return entry.line < value; }
    );

    return it != first_by_line.end() && it->line == line ? it->item : NONE;
}

std::size_t last_item_on_line(const std::vector<ItemLine>& last_by_line, const std::size_t line)
{
    auto it = boost::range::upper_bound
    (
          last_by_line
        , static_cast<std::uint32_t>(line)
        , [](const std::uint32_t value, const ItemLine& entry) { return value < entry.line; }
    );

    if (it == last_by_line.begin())
    {
        return NONE;
    }

    --it;
    return it->line == line ? it->item : NONE;
}

bool is_blank_line(const PassData& data, const std::size_t line_index)
{
    // An empty-looking line inside a comment or a literal is token content.
    return line_text(data.source, data.line_starts, line_index).find_first_not_of(BLANK_CHARS) == std::string_view::npos
        && data.structure.atomic_token_spans.count_containing(data.line_starts[line_index]) == 0;
}

std::size_t first_nonblank(const PassData& data, const std::size_t line_index)
{
    const std::size_t start = static_cast<std::size_t>(data.line_starts[line_index]);
    const std::size_t offset = line_text(data.source, data.line_starts, line_index).find_first_not_of(BLANK_CHARS);
    return offset == std::string_view::npos ? start : start + offset;
}

std::size_t last_nonblank(const PassData& data, const std::size_t line_index)
{
    const std::size_t start = static_cast<std::size_t>(data.line_starts[line_index]);
    const std::size_t offset = line_text(data.source, data.line_starts, line_index).find_last_not_of(BLANK_CHARS);
    return offset == std::string_view::npos ? start : start + offset;
}

std::optional<std::size_t> wanted_between_items(const PassData& data, const std::size_t previous_item, const std::size_t next_item)
{
    const BlankLineCounts& counts = data.settings.blank_lines().count_of_blank_lines;

    const std::optional<std::size_t> previous = count_for(data.items[previous_item].item.kind, false, counts);
    const std::optional<std::size_t> next = count_for(data.items[next_item].item.kind, true, counts);

    if (!previous.has_value() && !next.has_value())
    {
        return std::nullopt;
    }

    // The larger of the two neighbours' counts wins; an unset neighbour
    // cannot raise the result.
    return std::max(previous.value_or(0), next.value_or(0));
}

void adjust_run
(
      const PassData& data
    , const std::size_t previous_line
    , const std::size_t line_index
    , std::size_t& next_block
    , std::vector<BlankLinesDetail::Block>& open_blocks
)
{
    // A blank line after a line continuation is the last line of a
    // preprocessor directive: removing it would splice the next line in.
    const std::string_view previous_text = line_text(data.source, data.line_starts, previous_line);
    if (previous_text.ends_with("\\") || previous_text.ends_with("\\\r"))
    {
        return;
    }

    const std::size_t count = line_index - previous_line - 1;
    const BlankLinesSettings& blank_lines = data.settings.blank_lines();
    const bool in_code = is_inside_code(data.structure.blocks, next_block, open_blocks, data.line_starts[previous_line + 1]);
    const std::optional<std::size_t> keep_max = in_code ? blank_lines.keep_max_in_code : blank_lines.keep_max_in_declarations;

    const std::size_t previous_position = last_nonblank(data, previous_line);
    const std::size_t next_position = first_nonblank(data, line_index);

    const bool next_to_comment =
        data.structure.comment_spans.count_covering(static_cast<uint32_t>(previous_position)) > 0
        || data.structure.comment_spans.count_covering(static_cast<uint32_t>(next_position)) > 0;

    const std::size_t previous_item = last_item_on_line(data.last_by_line, previous_line);
    const std::size_t next_item = first_item_on_line(data.first_by_line, line_index);
    const bool between_items = previous_item != NONE && next_item != NONE && data.items[previous_item].next == next_item;

    std::size_t wanted = count;

    if (!next_to_comment)
    {
        const bool after_open_brace = data.source[previous_position] == TS::OPEN_BRACE.front();
        const bool before_close_brace = data.source[next_position] == TS::CLOSE_BRACE.front();

        if (after_open_brace || before_close_brace)
        {
            const bool remove_after = (in_code ? blank_lines.remove_after_open_brace_in_code
                                               : blank_lines.remove_after_open_brace_in_declarations).value_or(false);
            const bool remove_before = (in_code ? blank_lines.remove_before_close_brace_in_code
                                                : blank_lines.remove_before_close_brace_in_declarations).value_or(false);
            // An empty block has one run next to both braces: either flag may remove it.
            const bool remove = (after_open_brace && remove_after)
                             || (before_close_brace && remove_before);
            wanted = remove ? 0 : count;
        }
        else if (between_items)
        {
            const std::optional<std::size_t> between = wanted_between_items(data, previous_item, next_item);

            if (between.has_value())
            {
                wanted = *between;
            }
        }
    }

    if (keep_max.has_value())
    {
        wanted = std::min(wanted, *keep_max);
    }

    // The tail of the run is removed, so the kept lines keep their own endings.
    if (wanted < count)
    {
        const std::size_t cut_start = data.line_starts[previous_line + 1 + wanted];
        data.edits.push_back({cut_start, static_cast<std::size_t>(data.line_starts[line_index]), std::string{}});
    }
    else if (wanted > count && between_items && !next_to_comment)
    {
        const std::size_t run_offset = data.line_starts[previous_line + 1];
        data.edits.push_back({run_offset, run_offset, std::string(wanted - count, '\n')});
    }
}

void collect_run_edits(const PassData& data)
{
    std::size_t next_block = 0;
    std::vector<BlankLinesDetail::Block> open_blocks;

    std::size_t previous_line = NONE;
    bool in_run = false;

    for (std::size_t line_index = 0; line_index < data.line_starts.size(); ++line_index)
    {
        if (is_blank_line(data, line_index))
        {
            in_run = true;
            continue;
        }

        if (in_run && previous_line != NONE)
        {
            adjust_run(data, previous_line, line_index, next_block, open_blocks);
        }

        in_run = false;
        previous_line = line_index;
    }
}

// Insert blank lines between items that stand on adjacent lines and have none
// in between. A run with blank lines was already adjusted by the run pass.
void collect_item_edits(const PassData& data)
{
    for (std::size_t index = 0; index < data.items.size(); ++index)
    {
        const FlatItem& item = data.items[index];

        if (item.next == NONE)
        {
            continue;
        }

        const FlatItem& next = data.items[item.next];

        if (next.first_line != item.last_line + 1)
        {
            continue;
        }

        const std::optional<std::size_t> wanted_between = wanted_between_items(data, index, item.next);

        if (!wanted_between.has_value())
        {
            continue;
        }

        std::size_t wanted = *wanted_between;

        if (const std::optional<std::size_t> keep_max = data.settings.blank_lines().keep_max_in_declarations)
        {
            wanted = std::min(wanted, *keep_max);
        }

        if (wanted == 0)
        {
            continue;
        }

        // Comments and braces keep the author's layout; the run pass handles
        // lines next to '{' and '}'.
        if (boundary_line_has_comment(data, item.last_line)
            || boundary_line_has_comment(data, next.first_line)
            || data.source[last_nonblank(data, item.last_line)] == TS::OPEN_BRACE.front()
            || data.source[first_nonblank(data, next.first_line)] == TS::CLOSE_BRACE.front())
        {
            continue;
        }

        const std::size_t insert_at = data.line_starts[next.first_line];
        data.edits.push_back({insert_at, insert_at, std::string(wanted, '\n')});
    }
}

}  // namespace

std::string Apply(const std::string& source_code, const TSNode root, const Settings& settings)
{
    if (source_code.empty())
    {
        return source_code;
    }

    BlankLinesDetail::Structure structure;
    BlankLinesDetail::collect_structure(root, structure);
    structure.atomic_token_spans.finalize();
    structure.comment_spans.finalize();

    // The source size is capped at uint32_t max by the caller: starts fit in uint32_t.
    const std::vector<std::uint32_t> line_starts = collect_line_starts(source_code);
    const std::vector<FlatItem> items = build_items(structure, line_starts);

    std::vector<ItemLine> first_by_line;
    std::vector<ItemLine> last_by_line;
    build_line_index(items, first_by_line, last_by_line);

    std::vector<TextEdits::Edit> edits;
    const PassData data
    {
          source_code
        , settings
        , line_starts
        , structure
        , items
        , first_by_line
        , last_by_line
        , edits
    };

    collect_run_edits(data);
    collect_item_edits(data);

    return TextEdits::Apply(source_code, std::move(edits));
}

}  // namespace BlankLines
