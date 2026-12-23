#pragma once

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

#include "BraceText.h"
#include "Formatter/TextEdits.h"
#include "TS/SpanSet.h"

/**
 * @brief Internal helpers of the brace layout pass.
 */
namespace BraceDetail
{

struct PreviousLine
{
    std::size_t start = 0;
    std::size_t content_end = 0;
};

/**
 * @brief Finds the previous non-empty line before line_start.
 * @param source Source text.
 * @param line_start Start offset of the current line.
 * @return The previous line, or nullopt when there is none.
 */
std::optional<PreviousLine> previous_line(const std::string& source, std::size_t line_start);

/**
 * @brief Adds edits joining the opening brace to the previous line.
 * A trailing comment does not block the join: the brace moves before the
 * comment, and the comment stays in place.
 * @param source Source text.
 * @param previous Previous line data.
 * @param open Offset of the opening brace.
 * @param comment_spans Comment spans.
 * @param preproc_arg_spans Preprocessor argument spans.
 * @param edits Output edit list.
 */
void add_opening_join_edits
(
      const std::string& source
    , const PreviousLine& previous
    , std::size_t open
    , const TS::SpanSet& comment_spans
    , const TS::SpanSet& preproc_arg_spans
    , std::vector<TextEdits::Edit>& edits
);

/**
 * @brief Adds edits moving the opening brace to its own line (Allman).
 * A comment after the brace stays on the header line: the brace moves below
 * the comment.
 * @param source Source text.
 * @param open Offset of the opening brace.
 * @param comment_spans Comment spans.
 * @param edits Output edit list.
 */
void add_allman_open_edits
(
      const std::string& source
    , std::size_t open
    , const TS::SpanSet& comment_spans
    , std::vector<TextEdits::Edit>& edits
);

}  // namespace BraceDetail
