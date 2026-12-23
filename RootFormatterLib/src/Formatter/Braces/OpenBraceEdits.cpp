#include "OpenBraceEdits.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "BraceText.h"
#include "Formatter/TextEdits.h"
#include "TS/SpanSet.h"

namespace BraceDetail
{

namespace
{

bool is_space(const char ch)
{
    return is_horizontal_space(ch) || ch == '\n';
}

bool is_line_comment(const std::string& source, const TS::ByteSpan& span)
{
    return source.compare(span.start, LINE_COMMENT.size(), LINE_COMMENT) == 0;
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

}  // namespace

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

void add_opening_join_edits
(
      const std::string& source
    , const PreviousLine& previous
    , const std::size_t open
    , const TS::SpanSet& comment_spans
    , const TS::SpanSet& preproc_arg_spans
    , std::vector<TextEdits::Edit>& edits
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

void add_allman_open_edits
(
      const std::string& source
    , const std::size_t open
    , const TS::SpanSet& comment_spans
    , std::vector<TextEdits::Edit>& edits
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

}  // namespace BraceDetail
