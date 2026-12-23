#pragma once

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

#include "tree_sitter/api.h"

#include "Formatter/TextEdits.h"
#include "TS/NodeTypes.h"
#include "TS/SpanSet.h"

/**
 * @brief Internal helpers shared by the spacing passes.
 */
namespace SpacingDetail
{

using TS::SpanSet;
using TextEdits::Edit;

//////////////////////////////////////////////////////////////////////////////
// Token classification.
//////////////////////////////////////////////////////////////////////////////

bool is_preproc_node(std::string_view type);

// Container directives (#if/#ifdef/#else/#elif...): their body is regular code
// that gets formatted. Only the directive lines themselves are skipped.
bool is_preproc_container(std::string_view type);

// Tokens whose content the formatter must not change.
bool is_atomic_token(std::string_view type);

bool is_gap_space(char ch);

//////////////////////////////////////////////////////////////////////////////
// Gap edits.
//////////////////////////////////////////////////////////////////////////////

// Adds an edit for the gap [begin, end): exactly one space or nothing.
// Text that already matches the target gets no edit.
// merge_template_closers permits joining '>' + '>' inside template angle
// brackets: tree-sitter-cpp lexes ">>" there as two closing '>' tokens,
// and C++11 and later accept it.
void add_gap_edit
(
      const std::string& source
    , std::size_t begin
    , std::size_t end
    , bool want_space
    , const SpanSet& skip_spans
    , std::vector<Edit>& edits
    , bool merge_template_closers = false
);

// Normalizes the gap right before the token at open_position. Only the space
// next to the name is changed: if a comment sits in between (the character
// before the gap is not part of a name), the gap after it is left alone.
void add_prefix_gap_edit
(
      const std::string& source
    , std::size_t open_position
    , bool want_space
    , const SpanSet& skip_spans
    , std::vector<Edit>& edits
);

// Normalizes gaps around a single operator.
// Angle brackets keep a space when compacting: a < b > c must not
// turn into the potentially ambiguous a<b>c.
void add_operator_gap_edits
(
      const std::string& source
    , TSNode op
    , bool want_space
    , const SpanSet& skip_spans
    , std::vector<Edit>& edits
);

}  // namespace SpacingDetail
