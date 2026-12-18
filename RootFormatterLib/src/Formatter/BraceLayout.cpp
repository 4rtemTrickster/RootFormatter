#include "BraceLayout.h"

#include <cctype>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "tree_sitter/api.h"

#include "TextEdits.h"
#include "TS/NodeUtils.h"
#include "TS/SpanSet.h"

namespace
{

using Edit = TextEdits::Edit;

// tree-sitter node types whose braces are part of the node.
constexpr const char* COMPOUND_STATEMENT     = "compound_statement";
constexpr const char* FIELD_DECLARATION_LIST = "field_declaration_list";
constexpr const char* DECLARATION_LIST       = "declaration_list";
constexpr const char* ENUMERATOR_LIST        = "enumerator_list";

constexpr const char* DO_STATEMENT    = "do_statement";
constexpr const char* WHILE_STATEMENT = "while_statement";
constexpr const char* COMMENT        = "comment";
constexpr const char* PREPROC_ARG   = "preproc_arg";

constexpr const char* OPEN_BRACE  = "{";
constexpr const char* CLOSE_BRACE = "}";

constexpr const char* ELSE_KEYWORD  = "else";
constexpr const char* CATCH_KEYWORD = "catch";
constexpr const char* WHILE_KEYWORD = "while";

constexpr std::string_view LINE_COMMENT        = "//";
constexpr std::string_view BLOCK_COMMENT_START = "/*";
constexpr std::string_view BLOCK_COMMENT_END   = "*/";

constexpr std::size_t NOT_FOUND = std::string::npos;

bool is_block_node(const std::string_view type)
{
    return type == COMPOUND_STATEMENT
        || type == FIELD_DECLARATION_LIST
        || type == DECLARATION_LIST
        || type == ENUMERATOR_LIST;
}

bool is_horizontal_space(const char ch)
{
    return ch == ' ' || ch == '\t' || ch == '\r';
}

bool is_identifier_char(const char ch)
{
    const unsigned char value = static_cast<unsigned char>(ch);
    return std::isalnum(value) != 0 || value == '_';
}

std::string_view trim_horizontal(std::string_view text)
{
    while (!text.empty() && is_horizontal_space(text.front()))
    {
        text.remove_prefix(1);
    }

    while (!text.empty() && is_horizontal_space(text.back()))
    {
        text.remove_suffix(1);
    }

    return text;
}

bool is_space_between(const std::string& source, const std::size_t begin, const std::size_t end)
{
    for (std::size_t i = begin; i < end; ++i)
    {
        if (!is_horizontal_space(source[i]))
        {
            return false;
        }
    }

    return true;
}

std::size_t line_start_of(const std::string& source, const std::size_t position)
{
    const std::size_t newline = source.rfind('\n', position);
    return newline == NOT_FOUND ? 0 : newline + 1;
}

std::size_t line_end_of(const std::string& source, const std::size_t position)
{
    const std::size_t newline = source.find('\n', position);
    return newline == NOT_FOUND ? source.size() : newline;
}

// The brace position is the first non-space on the line.
bool is_at_line_start(const std::string& source, const std::size_t position)
{
    return is_space_between(source, line_start_of(source, position), position);
}

// After the brace only spaces or a comment until the line end.
bool is_at_line_end(const std::string& source, const std::size_t position)
{
    const std::size_t line_end = line_end_of(source, position);

    // The brace is at the newline position: nothing follows it.
    if (line_end <= position)
    {
        return true;
    }

    const std::string_view tail = trim_horizontal(std::string_view(source.data() + position + 1, line_end - position - 1));

    if (tail.empty())
    {
        return true;
    }

    if (tail.starts_with(LINE_COMMENT))
    {
        return true;
    }

    if (!tail.starts_with(BLOCK_COMMENT_START))
    {
        return false;
    }

    // After the block comment closes only spaces are allowed:
    // otherwise code remains on the brace line.
    const std::size_t comment_end = tail.find(BLOCK_COMMENT_END, BLOCK_COMMENT_START.size());
    if (comment_end == std::string_view::npos)
    {
        return false;
    }

    return trim_horizontal(tail.substr(comment_end + BLOCK_COMMENT_END.size())).empty();
}

struct PreviousLine
{
    std::size_t start = 0;
    std::size_t content_end = 0;
};

// Previous non-empty line before line_start.
std::optional<PreviousLine> previous_line(const std::string& source, const std::size_t line_start)
{
    if (line_start == 0)
    {
        return std::nullopt;
    }

    PreviousLine previous;
    previous.start = line_start >= 2 ? line_start_of(source, line_start - 2) : 0;

    std::size_t content_end = line_start;
    while (content_end > previous.start)
    {
        const char ch = source[content_end - 1];
        if (ch == '\n' || is_horizontal_space(ch))
        {
            --content_end;
            continue;
        }

        break;
    }

    if (content_end == previous.start)
    {
        return std::nullopt;
    }

    previous.content_end = content_end;
    return previous;
}

bool is_space(const char ch)
{
    return is_horizontal_space(ch) || ch == '\n';
}

// Whether the code ending at code_end can take the opening brace.
// Joining is forbidden if the code is empty, continues with '\',
// ends a statement or a block, starts a directive or is inside a macro.
bool can_join_code
(
      const std::string& source
    , const std::size_t code_start
    , const std::size_t code_end
    , const TS::SpanSet& preproc_arg_spans
)
{
    if (code_end <= code_start)
    {
        return false;
    }

    const std::string_view code = trim_horizontal(std::string_view(source.data() + code_start, code_end - code_start));

    if (code.empty() || code.front() == '#')
    {
        return false;
    }

    const char last = code.back();
    if (last == '\\' || last == ';' || last == '{' || last == '}')
    {
        return false;
    }

    return preproc_arg_spans.count_covering(static_cast<uint32_t>(code_end - 1)) == 0;
}

bool is_line_comment(const std::string& source, const TS::ByteSpan& span)
{
    return source.compare(span.start, LINE_COMMENT.size(), LINE_COMMENT) == 0;
}

// Adds edits joining the opening brace to the previous line.
// A trailing comment does not block the join: the brace moves before the
// comment, and the comment stays in place.
void add_opening_join_edits
(
      const std::string& source
    , const PreviousLine& previous
    , const std::size_t open
    , const TS::SpanSet& comment_spans
    , const TS::SpanSet& preproc_arg_spans
    , std::vector<Edit>& edits
)
{
    const uint32_t last_position = static_cast<uint32_t>(previous.content_end - 1);
    const std::optional<TS::ByteSpan> comment = comment_spans.find_covering(last_position);

    std::size_t code_start = previous.start;
    std::size_t code_end = previous.content_end;

    if (comment)
    {
        const bool line_comment = is_line_comment(source, *comment);

        // A line comment spliced from an earlier line is not a trailing
        // comment of the previous line.
        if (line_comment && comment->start < previous.start)
        {
            return;
        }

        // Whatever follows the brace would move onto the comment line:
        // only join when the brace ends its line.
        if (!is_at_line_end(source, open))
        {
            return;
        }

        // A line comment always starts on its line; a block comment may start
        // on an earlier one, so the code before it is searched across breaks.
        code_end = comment->start;
        while (code_end > 0)
        {
            const char before = source[code_end - 1];
            if (!(line_comment ? is_horizontal_space(before) : is_space(before)))
            {
                break;
            }

            --code_end;
        }

        // The last "code" character may itself be a comment tail (e.g. a line
        // comment before the block comment): the brace must not move inside it.
        if (code_end == 0 || comment_spans.count_covering(static_cast<uint32_t>(code_end - 1)) > 0)
        {
            return;
        }

        if (!line_comment)
        {
            code_start = line_start_of(source, code_end - 1);
        }
    }

    if (!can_join_code(source, code_start, code_end, preproc_arg_spans))
    {
        return;
    }

    if (comment)
    {
        // The gap between the code and the comment becomes " { ",
        // and the brace line is dropped: the comment stays in place.
        edits.push_back({code_end, comment->start, " { "});
        edits.push_back({comment->end, open + 1, ""});
        return;
    }

    edits.push_back({previous.content_end, open, " "});
}

// In Allman style the opening brace goes to its own line. A comment after
// the brace stays on the header line: the brace moves below the comment.
void add_allman_open_edits
(
      const std::string& source
    , const std::size_t open
    , const TS::SpanSet& comment_spans
    , std::vector<Edit>& edits
)
{
    std::size_t comment_position = open + 1;
    while (comment_position < source.size() && is_horizontal_space(source[comment_position]))
    {
        ++comment_position;
    }

    const std::optional<TS::ByteSpan> comment = comment_position < source.size()
        ? comment_spans.find_covering(static_cast<uint32_t>(comment_position))
        : std::nullopt;

    // Only a comment starting right after the brace and ending its line is
    // left behind: code after it would otherwise move outside the block.
    const bool comment_ends_line = comment
        && comment->start == comment_position
        && trim_horizontal(std::string_view(source).substr(comment->end, line_end_of(source, comment->end) - comment->end)).empty();

    if (!comment_ends_line)
    {
        if (is_at_line_end(source, open))
        {
            edits.push_back({open, open, "\n"});
        }

        return;
    }

    std::size_t code_end = open;
    while (code_end > 0 && is_horizontal_space(source[code_end - 1]))
    {
        --code_end;
    }

    // The brace leaves the header line; the comment stays on it.
    edits.push_back({code_end, comment->start, " "});
    edits.push_back({comment->end, comment->end, "\n{"});
}

struct BracePair
{
    std::size_t open  = 0;
    std::size_t close = 0;
};

void collect_brace_pairs(const TSNode root, std::vector<BracePair>& pairs)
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

        if (is_block_node(ts_node_type(node)))
        {
            std::optional<std::size_t> open;
            std::optional<std::size_t> close;

            const uint32_t child_count = ts_node_child_count(node);
            for (uint32_t i = 0; i < child_count; ++i)
            {
                const TSNode child = ts_node_child(node, i);
                const std::string_view type = ts_node_type(child);

                if (!open && type == OPEN_BRACE)
                {
                    open = ts_node_start_byte(child);
                }
                else if (open && type == CLOSE_BRACE)
                {
                    close = ts_node_start_byte(child);
                }
            }

            if (open && close && *close > *open)
            {
                pairs.push_back({*open, *close});
            }
        }

        const uint32_t child_count = ts_node_child_count(node);
        for (uint32_t i = 0; i < child_count; ++i)
        {
            pending.push_back(ts_node_child(node, i));
        }
    }
}

// Collects comment and preprocessor argument spans in one traversal:
// "is the position inside" checks then run in O(log n) instead of walking
// up parents (ts_node_parent descends from the root on every step).
void collect_context_spans
(
      const TSNode root
    , TS::SpanSet& comment_spans
    , TS::SpanSet& preproc_arg_spans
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

        if (type == COMMENT)
        {
            comment_spans.add({ts_node_start_byte(node), ts_node_end_byte(node)});
        }
        else if (type == PREPROC_ARG)
        {
            preproc_arg_spans.add({ts_node_start_byte(node), ts_node_end_byte(node)});
        }

        const uint32_t child_count = ts_node_child_count(node);
        for (uint32_t i = 0; i < child_count; ++i)
        {
            pending.push_back(ts_node_child(node, i));
        }
    }

    comment_spans.finalize();
    preproc_arg_spans.finalize();
}

// The while belongs to do-while, not to a plain while loop.
bool is_do_while_keyword(const TSNode root, const uint32_t position)
{
    for (TSNode node = TS::find_node_at(root, position); !ts_node_is_null(node); node = ts_node_parent(node))
    {
        const std::string_view type = ts_node_type(node);

        if (type == DO_STATEMENT)
        {
            return true;
        }

        if (type == WHILE_STATEMENT)
        {
            return false;
        }
    }

    return false;
}

bool starts_with_keyword(const std::string& source, const std::size_t position, const std::string_view keyword)
{
    if (position + keyword.size() > source.size())
    {
        return false;
    }

    if (source.compare(position, keyword.size(), keyword.data(), keyword.size()) != 0)
    {
        return false;
    }

    const std::size_t after = position + keyword.size();
    return after == source.size() || !is_identifier_char(source[after]);
}

// Position of the else/catch/while keyword right after close on the same line.
std::optional<std::size_t> chain_keyword_after(const std::string& source, const std::size_t close)
{
    const std::size_t line_end = line_end_of(source, close);

    std::size_t position = close + 1;
    while (position < line_end && is_horizontal_space(source[position]))
    {
        ++position;
    }

    for (const std::string_view keyword : {std::string_view(ELSE_KEYWORD), std::string_view(CATCH_KEYWORD), std::string_view(WHILE_KEYWORD)})
    {
        if (starts_with_keyword(source, position, keyword))
        {
            return position;
        }
    }

    return std::nullopt;
}

bool is_multiline(const std::string& source, const BracePair& pair)
{
    const std::size_t newline = source.find('\n', pair.open);
    return newline != NOT_FOUND && newline < pair.close;
}

bool has_content_between(const std::string& source, const BracePair& pair)
{
    for (std::size_t i = pair.open + 1; i < pair.close; ++i)
    {
        if (!is_horizontal_space(source[i]))
        {
            return true;
        }
    }

    return false;
}

// Joins close with else/catch/while that starts the next line.
void add_chain_join_edit
(
      const std::string& source
    , const TSNode root
    , const TS::SpanSet& preproc_arg_spans
    , const std::size_t close
    , std::vector<Edit>& edits
)
{
    std::size_t position = close + 1;
    while (position < source.size() && is_horizontal_space(source[position]))
    {
        ++position;
    }

    if (position >= source.size() || source[position] != '\n')
    {
        return;
    }

    ++position;
    while (position < source.size() && is_horizontal_space(source[position]))
    {
        ++position;
    }

    for (const std::string_view keyword : {std::string_view(ELSE_KEYWORD), std::string_view(CATCH_KEYWORD), std::string_view(WHILE_KEYWORD)})
    {
        if (!starts_with_keyword(source, position, keyword))
        {
            continue;
        }

        const uint32_t keyword_position = static_cast<uint32_t>(position);

        if (keyword == WHILE_KEYWORD && !is_do_while_keyword(root, keyword_position))
        {
            return;
        }

        if (preproc_arg_spans.count_covering(keyword_position) > 0)
        {
            return;
        }

        edits.push_back({close + 1, position, " "});
        return;
    }
}

void collect_multiline_edits
(
      const std::string& source
    , const TSNode root
    , const std::vector<BracePair>& pairs
    , const BraceStyle style
    , const TS::SpanSet& comment_spans
    , const TS::SpanSet& preproc_arg_spans
    , std::vector<Edit>& edits
)
{
    const bool allman = style == BraceStyle::Allman;

    for (const BracePair& pair : pairs)
    {
        if (!is_multiline(source, pair))
        {
            continue;
        }

        // Opening brace: only at a line boundary.
        const bool open_at_start = is_at_line_start(source, pair.open);

        if (allman)
        {
            if (!open_at_start)
            {
                add_allman_open_edits(source, pair.open, comment_spans, edits);
            }
        }
        else if (open_at_start)
        {
            const auto previous = previous_line(source, line_start_of(source, pair.open));
            if (previous)
            {
                add_opening_join_edits(source, *previous, pair.open, comment_spans, preproc_arg_spans, edits);
            }
        }

        // Closing brace: only at the line start.
        if (!is_at_line_start(source, pair.close))
        {
            continue;
        }

        if (allman)
        {
            if (chain_keyword_after(source, pair.close))
            {
                edits.push_back({pair.close + 1, pair.close + 1, "\n"});
            }
        }
        else
        {
            add_chain_join_edit(source, root, preproc_arg_spans, pair.close, edits);
        }
    }
}

void collect_single_line_edits
(
      const std::string& source
    , const TSNode root
    , const std::vector<BracePair>& pairs
    , const BraceStyle style
    , const TS::SpanSet& comment_spans
    , const TS::SpanSet& preproc_arg_spans
    , std::vector<Edit>& edits
)
{
    for (const BracePair& pair : pairs)
    {
        if (is_multiline(source, pair) || !has_content_between(source, pair))
        {
            continue;
        }

        if (style == BraceStyle::Allman)
        {
            if (!is_at_line_start(source, pair.open))
            {
                edits.push_back({pair.open, pair.open, "\n"});
            }

            if (chain_keyword_after(source, pair.close))
            {
                edits.push_back({pair.close + 1, pair.close + 1, "\n"});
            }
        }
        else
        {
            // The opening brace on its own line is joined with the header:
            // the attach style promises braces on the header line.
            if (is_at_line_start(source, pair.open))
            {
                const auto previous = previous_line(source, line_start_of(source, pair.open));
                if (previous)
                {
                    add_opening_join_edits(source, *previous, pair.open, comment_spans, preproc_arg_spans, edits);
                }
            }

            add_chain_join_edit(source, root, preproc_arg_spans, pair.close, edits);
        }

        edits.push_back({pair.open + 1, pair.open + 1, "\n"});
        edits.push_back({pair.close, pair.close, "\n"});
    }
}

}  // namespace

namespace BraceLayout
{

LayoutResult ApplyMultilineStyle(const std::string& source_code, const TSNode root, const BraceStyle style)
{
    std::vector<BracePair> pairs;
    collect_brace_pairs(root, pairs);

    TS::SpanSet comment_spans;
    TS::SpanSet preproc_arg_spans;
    collect_context_spans(root, comment_spans, preproc_arg_spans);

    std::vector<Edit> edits;
    collect_multiline_edits(source_code, root, pairs, style, comment_spans, preproc_arg_spans, edits);

    const bool inserted_newline = TextEdits::InsertsNewline(edits);
    return {TextEdits::Apply(source_code, std::move(edits)), inserted_newline};
}

LayoutResult ApplySingleLineStyle(const std::string& source_code, const TSNode root, const BraceStyle style)
{
    std::vector<BracePair> pairs;
    collect_brace_pairs(root, pairs);

    TS::SpanSet comment_spans;
    TS::SpanSet preproc_arg_spans;
    collect_context_spans(root, comment_spans, preproc_arg_spans);

    std::vector<Edit> edits;
    collect_single_line_edits(source_code, root, pairs, style, comment_spans, preproc_arg_spans, edits);

    const bool inserted_newline = TextEdits::InsertsNewline(edits);
    return {TextEdits::Apply(source_code, std::move(edits)), inserted_newline};
}

}  // namespace BraceLayout



