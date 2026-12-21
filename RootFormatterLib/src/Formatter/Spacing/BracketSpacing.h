#pragma once

#include <optional>
#include <string>
#include <vector>

#include "SpacingCommon.h"

namespace SpacingDetail
{

enum class BracketKind
{
    Paren,
    Brace,
    Angle,
};

/**
 * @brief Which bracket pairs to normalize and with which settings.
 */
struct BracketRule
{
    BracketKind kind;
    std::optional<bool> inside;
    std::optional<bool> inside_empty;
};

/**
 * @brief Collects edits normalizing gaps inside bracket pairs of one kind.
 * @param source Source text.
 * @param root Root of the parse tree.
 * @param rule Bracket kind and padding settings.
 * @param skip_spans Spans the pass must not touch.
 * @param edits Output edit list.
 */
void collect_bracket_edits
(
      const std::string& source
    , TSNode root
    , const BracketRule& rule
    , const SpanSet& skip_spans
    , std::vector<Edit>& edits
);

/**
 * @brief Collects edits normalizing the gap before template angle brackets.
 * @param source Source text.
 * @param root Root of the parse tree.
 * @param want_space Whether a space before '<' is wanted.
 * @param skip_spans Spans the pass must not touch.
 * @param edits Output edit list.
 */
void collect_template_prefix_edits
(
      const std::string& source
    , TSNode root
    , bool want_space
    , const SpanSet& skip_spans
    , std::vector<Edit>& edits
);

}  // namespace SpacingDetail
