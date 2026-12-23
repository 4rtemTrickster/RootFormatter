#pragma once

#include <string>
#include <vector>

#include "SpacingCommon.h"
#include "Settings/Settings.h"

namespace SpacingDetail
{

/**
 * @brief Collects edits normalizing pointer/reference modifier spacing.
 * @param source Source text.
 * @param root Root of the parse tree.
 * @param settings Modifier spacing per semantic location.
 * @param skip_spans Spans the pass must not touch.
 * @param edits Output edit list.
 */
void collect_type_modifier_edits
(
      const std::string& source
    , TSNode root
    , const TypeModifierSpacingSettings& settings
    , const SpanSet& skip_spans
    , std::vector<Edit>& edits
);

}  // namespace SpacingDetail
