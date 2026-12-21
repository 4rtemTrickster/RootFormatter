#include "BraceLayout.h"

#include <cstddef>
#include <string>
#include <utility>
#include <vector>

#include "tree_sitter/api.h"

#include "BracePairs.h"
#include "BraceText.h"
#include "OpenBraceEdits.h"
#include "Formatter/TextEdits.h"
#include "TS/SpanSet.h"

namespace
{

using BraceDetail::BracePair;
using BraceDetail::add_allman_open_edits;
using BraceDetail::add_chain_join_edit;
using BraceDetail::add_opening_join_edits;
using BraceDetail::chain_keyword_after;
using BraceDetail::has_content_between;
using BraceDetail::is_at_line_start;
using BraceDetail::is_multiline;
using BraceDetail::line_start_of;
using BraceDetail::previous_line;

void collect_multiline_edits
(
      const std::string& source
    , const TSNode root
    , const std::vector<BracePair>& pairs
    , const BraceStyle style
    , const TS::SpanSet& comment_spans
    , const TS::SpanSet& preproc_arg_spans
    , std::vector<TextEdits::Edit>& edits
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
    , std::vector<TextEdits::Edit>& edits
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
    BraceDetail::collect_brace_pairs(root, pairs);

    TS::SpanSet comment_spans;
    TS::SpanSet preproc_arg_spans;
    BraceDetail::collect_context_spans(root, comment_spans, preproc_arg_spans);

    std::vector<TextEdits::Edit> edits;
    collect_multiline_edits(source_code, root, pairs, style, comment_spans, preproc_arg_spans, edits);

    const bool inserted_newline = TextEdits::InsertsNewline(edits);
    return {TextEdits::Apply(source_code, std::move(edits)), inserted_newline};
}

LayoutResult ApplySingleLineStyle(const std::string& source_code, const TSNode root, const BraceStyle style)
{
    std::vector<BracePair> pairs;
    BraceDetail::collect_brace_pairs(root, pairs);

    TS::SpanSet comment_spans;
    TS::SpanSet preproc_arg_spans;
    BraceDetail::collect_context_spans(root, comment_spans, preproc_arg_spans);

    std::vector<TextEdits::Edit> edits;
    collect_single_line_edits(source_code, root, pairs, style, comment_spans, preproc_arg_spans, edits);

    const bool inserted_newline = TextEdits::InsertsNewline(edits);
    return {TextEdits::Apply(source_code, std::move(edits)), inserted_newline};
}

}  // namespace BraceLayout
