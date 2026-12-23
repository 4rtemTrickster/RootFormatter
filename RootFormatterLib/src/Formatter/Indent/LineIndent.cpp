#include "LineIndent.h"

#include <algorithm>
#include <boost/algorithm/cxx11/all_of.hpp>
#include <boost/range/algorithm/binary_search.hpp>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "tree_sitter/api.h"

#include "Settings/Settings.h"
#include "TS/SpanSet.h"
#include "TS/TokenText.h"
#include "TS/Types.h"

namespace IndentDetail
{

namespace
{

using TS::ByteSpan;
using TS::SpanSet;

constexpr const char* LINE_LEADING_WHITESPACE = " \t\r";
constexpr const char* CLOSING_BRACE_LINE      = "}\n";

int count_continuation
(
      const SpanSet& plain_continuation_spans
    , const SpanSet& block_containing_continuation_spans
    , const SpanSet& block_spans
    , const uint32_t position
)
{
    // Plain continuation spans contain no nested blocks and cannot be
    // overlapped by them: count their boundaries with binary search. count_covering, not
    // count_containing: a line may start exactly at the first character
    // of a construct (e.g. the ':' of a constructor initializer list).
    int count = plain_continuation_spans.count_covering(position);

    // For spans with a block starting inside them (e.g. a lambda body
    // in an argument list), an exact per-position check is needed.
    for (const ByteSpan& span : block_containing_continuation_spans.spans())
    {
        if (!(span.start < position && position < span.end))
        {
            continue;
        }

        // The innermost covering block has the largest start: a block starting
        // after the continuation span supersedes it.
        const std::optional<ByteSpan> innermost_block = block_spans.find_covering(position);
        const bool superseded_by_block = innermost_block && span.start < innermost_block->start;

        if (!superseded_by_block)
        {
            ++count;
        }
    }

    return count;
}

int clamp_to_zero(const int value)
{
    return std::max(0, value);
}

// Indent level cap: on pathologically deep input the indent
// grows linearly with depth and makes the output quadratic. The cap
// keeps the output readable and linear in size.
constexpr int MAX_INDENT_LEVELS = 100;

// Indent text for the given nesting level count.
// indent_size sets the characters per level for both styles:
// 2 with spaces means two spaces, 2 with tabs means two tabs.
std::string make_indent(const int levels, const Settings& settings)
{
    if (levels <= 0) { return {}; }

    const std::size_t indent_length = static_cast<std::size_t>(std::min(levels, MAX_INDENT_LEVELS)) * settings.indent_size();
    const char fill = settings.indent_style() == IndentStyle::Tabs ? '\t' : ' ';

    return std::string(indent_length, fill);
}

// The line is preserved as is (without the trailing CR), with an added LF.
std::string preserve_line(const std::string_view line)
{
    std::string_view preserved = line;
    if (!preserved.empty() && preserved.back() == '\r')
    {
        preserved.remove_suffix(1);
    }

    return std::string(preserved) + '\n';
}

// Shifts the baseline indent by delta levels (in characters of the given style).
std::string shift_indent(const std::string& base, const int delta, const Settings& settings)
{
    const std::size_t unit = settings.indent_size();
    const char fill = settings.indent_style() == IndentStyle::Tabs ? '\t' : ' ';

    if (delta > 0)
    {
        return base + std::string(static_cast<std::size_t>(delta) * unit, fill);
    }

    if (delta < 0)
    {
        const std::size_t remove = static_cast<std::size_t>(-delta) * unit;
        return base.size() > remove ? base.substr(0, base.size() - remove) : std::string{};
    }

    return base;
}

}  // namespace

std::string format_line
(
      const std::string_view line
    , const std::size_t line_offset
    , const SpanSet& block_spans
    , const SpanSet& statement_spans
    , const SpanSet& plain_continuation_spans
    , const SpanSet& block_containing_continuation_spans
    , const SpanSet& atomic_token_spans
    , const SpanSet& preproc_arg_spans
    , const SpanSet& namespace_spans
    , const SpanSet& access_specifier_spans
    , const std::vector<std::size_t>& inserted_line_starts
    , KeepBaseline& keep_baseline
    , const Settings& settings
    , const Settings& inserted_settings
)
{
    const std::size_t first = line.find_first_not_of(LINE_LEADING_WHITESPACE);
    const std::size_t first_offset = (std::string_view::npos == first) ? 0 : first;
    const uint32_t position = static_cast<uint32_t>(line_offset + first_offset);

    // Line start inside a string literal or comment: token
    // content (including indentation) must not change.
    if (atomic_token_spans.count_containing(position) > 0)
    {
        return preserve_line(line);
    }

    if (std::string_view::npos == first)
    {
        return std::string(TS::NEW_LINE);
    }

    std::string_view content = line.substr(first);

    // Line end inside a token: trailing spaces are part of its content.
    std::size_t last = line.size() - 1;
    if (line[last] == '\r' && last > 0)
    {
        --last;
    }

    const uint32_t last_position = static_cast<uint32_t>(line_offset + last);
    const bool token_continues_after_line = atomic_token_spans.count_containing(last_position) > 0;

    while (!content.empty())
    {
        const char back = content.back();

        // CR is always normalized to LF: it marks a line end, not content.
        if (back == '\r')
        {
            content.remove_suffix(1);
            continue;
        }

        if (!token_continues_after_line && (back == ' ' || back == '\t'))
        {
            content.remove_suffix(1);
            continue;
        }

        break;
    }

    if (content.empty())
    {
        return std::string(TS::NEW_LINE);
    }

    const bool inside_preproc_arg = preproc_arg_spans.count_covering(position) > 0;

    // Keep: indents are not recomputed, the original leading whitespace is kept.
    // Macro continuations are still preserved entirely, trailing spaces of
    // ordinary lines are removed.
    if (settings.indent_style() == IndentStyle::Keep)
    {
        if (inside_preproc_arg)
        {
            return preserve_line(line);
        }

        std::string result;
        result.reserve(line.size());
        result.append(line.data(), first);
        result.append(content);
        result.push_back('\n');
        return result;
    }

    // The line was created by the brace pass: it has no original indent, so
    // Keep cannot "preserve" it and such a line is formatted normally.
    const bool inserted_line = !inserted_line_starts.empty()
        && boost::range::binary_search(inserted_line_starts, line_offset);

    const bool keep_namespace = settings.namespace_style() == NamespaceStyle::Keep
                              && namespace_spans.count_containing(position) > 0;

    const char first_char = content.front();

    int depth = block_spans.count_containing(position) + statement_spans.count_covering(position);

    // Namespace indentation is disabled: blocks inside a namespace
    // definition are not counted.
    if (settings.namespace_style() == NamespaceStyle::NoIndent)
    {
        depth -= namespace_spans.count_containing(position);
    }

    int continuation = count_continuation(plain_continuation_spans, block_containing_continuation_spans, block_spans, position);

    if (first_char == ')' || first_char == ']' || first_char == '}')
    {
        continuation = clamp_to_zero(continuation - 1);
    }

    if (access_specifier_spans.count_covering(position) > 0)
    {
        --depth;
    }

    // Namespace Keep: keep the text indent, preserve the original leading whitespace.
    // Indentation inside a namespace block is not recomputed.
    if (keep_namespace && !inserted_line)
    {
        int preserved_depth = depth;
        if (first_char == '}' && block_spans.ends_at(position + 1))
        {
            --preserved_depth;
        }

        keep_baseline =
        {
              std::string(line.data(), first)
            , clamp_to_zero(preserved_depth) + continuation
            , true
        };

        std::string result;
        result.reserve(line.size());
        result.append(line.data(), first);
        result.append(content);
        result.push_back('\n');
        return result;
    }

    // Macro body continuation lines keep their original spaces even if
    // they start with '#' (stringization or a nested directive).
    if (inside_preproc_arg)
    {
        return preserve_line(line);
    }

    // Preprocessor directives always start at column zero.
    if (content.front() == '#')
    {
        return std::string(content) + '\n';
    }

    // For inserted lines inside a namespace under Keep, the indent character and size
    // come from the Normalize mechanism (text detection), not from the configuration:
    // other lines in this mode keep their original indent as is.
    const Settings& line_settings = (keep_namespace && inserted_line) ? inserted_settings : settings;

    // Indent of an inserted line inside a namespace under Keep: offset by the level
    // difference relative to the last preserved line.
    const auto make_line_prefix = [&](const int level) -> std::string
    {
        if (!keep_namespace)
        {
            return make_indent(level, line_settings);
        }

        std::string prefix = keep_baseline.valid
            ? shift_indent(keep_baseline.prefix, level - keep_baseline.level, line_settings)
            : make_indent(level, line_settings);

        keep_baseline = {prefix, level, true};
        return prefix;
    };

    // A line of closing braces only (possibly separated by spaces):
    // each one is printed at its level.
    const bool only_closing_braces = boost::algorithm::all_of(content, [](const char ch)
    {
        return ch == '}' || ch == ' ' || ch == '\t';
    });

    if (only_closing_braces)
    {
        std::string result;
        int brace_level = depth + continuation;

        for (std::size_t i = 0; i < content.size(); ++i)
        {
            if (content[i] != '}')
            {
                continue;
            }

            if (block_spans.ends_at(position + static_cast<uint32_t>(i) + 1))
            {
                --brace_level;
            }

            result += make_line_prefix(clamp_to_zero(brace_level)) + CLOSING_BRACE_LINE;
        }

        return result;
    }

    if (first_char == '}' && block_spans.ends_at(position + 1))
    {
        --depth;
    }

    const int indent_levels = clamp_to_zero(depth) + continuation;

    return make_line_prefix(indent_levels) + std::string(content) + '\n';
}

}  // namespace IndentDetail
