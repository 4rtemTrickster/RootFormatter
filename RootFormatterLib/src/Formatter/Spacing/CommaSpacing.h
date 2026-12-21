#pragma once

#include <string>
#include <vector>

#include "SpacingCommon.h"

namespace SpacingDetail
{

/**
 * @brief Collects edits normalizing gaps around commas (and for-header semicolons).
 * @param source Source text.
 * @param root Root of the parse tree.
 * @param want_space Whether a space is wanted after the separator.
 * @param skip_spans Spans the pass must not touch.
 * @param edits Output edit list.
 */
void collect_comma_edits
(
      const std::string& source
    , TSNode root
    , bool want_space
    , const SpanSet& skip_spans
    , std::vector<Edit>& edits
);

}  // namespace SpacingDetail
