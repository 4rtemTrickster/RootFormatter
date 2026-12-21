#include "Spacing.h"

#include <cstddef>
#include <string>
#include <utility>
#include <vector>

#include <boost/range/algorithm/stable_sort.hpp>

#include "tree_sitter/api.h"

#include "BracketSpacing.h"
#include "CommaSpacing.h"
#include "KeywordParenSpacing.h"
#include "OperatorSpacing.h"
#include "SkipSpans.h"
#include "SpacingCommon.h"
#include "TypeModifierSpacing.h"
#include "TS/SpanSet.h"
#include "Formatter/TextEdits.h"

namespace
{

using SpacingDetail::BracketKind;
using SpacingDetail::BracketRule;
using SpacingDetail::Edit;
using SpacingDetail::SpanSet;

// Sorts edits and drops overlapping ones: for equal ranges
// the first collected wins (the order is stable).
std::vector<Edit> deduplicate(std::vector<Edit> edits)
{
    if (edits.empty())
    {
        return edits;
    }

    boost::range::stable_sort(edits, [](const Edit& lhs, const Edit& rhs)
    {
        if (lhs.start != rhs.start)
        {
            return lhs.start < rhs.start;
        }

        return lhs.end < rhs.end;
    });

    std::vector<Edit> unique;
    unique.reserve(edits.size());

    std::size_t cursor = 0;
    for (Edit& edit : edits)
    {
        if (!unique.empty())
        {
            const Edit& last = unique.back();

            // Zero-width insertions at one position do not overlap, so the
            // cursor check below misses them: two passes padding the same
            // empty gap would both be applied. Keep the first one.
            if (edit.start == last.start && edit.end == last.end)
            {
                continue;
            }

            if (edit.start < cursor)
            {
                continue;
            }
        }

        cursor = edit.end;
        unique.push_back(std::move(edit));
    }

    return unique;
}

}  // namespace

std::string Spacing::Apply(const std::string& source_code, const TSNode root, const Settings& settings)
{
    std::vector<Edit> edits;

    SpanSet skip_spans;
    SpacingDetail::collect_skip_spans(source_code, root, skip_spans);

    // Bracket padding never touches gaps owned by the comma/semicolon pass.
    SpacingDetail::collect_bracket_edits
    (
          source_code
        , root
        , {BracketKind::Paren, settings.inside_parentheses(), settings.inside_empty_parentheses()}
        , skip_spans
        , edits
    );

    SpacingDetail::collect_bracket_edits
    (
          source_code
        , root
        , {BracketKind::Brace, settings.inside_braces(), settings.inside_empty_braces()}
        , skip_spans
        , edits
    );

    SpacingDetail::collect_bracket_edits
    (
          source_code
        , root
        , {BracketKind::Angle, settings.inside_angle_brackets(), settings.inside_empty_angle_brackets()}
        , skip_spans
        , edits
    );

    if (settings.before_angle_brackets().has_value())
    {
        SpacingDetail::collect_template_prefix_edits(source_code, root, *settings.before_angle_brackets(), skip_spans, edits);
    }

    if (settings.around_operators().has_value())
    {
        SpacingDetail::collect_operator_edits(source_code, root, *settings.around_operators(), skip_spans, edits);
    }

    if (settings.after_comma().has_value())
    {
        SpacingDetail::collect_comma_edits(source_code, root, *settings.after_comma(), skip_spans, edits);
    }

    if (settings.before_keyword_parens().has_value())
    {
        SpacingDetail::collect_keyword_paren_edits(source_code, root, *settings.before_keyword_parens(), skip_spans, edits);
    }

    SpacingDetail::collect_type_modifier_edits(source_code, root, settings.type_modifiers(), skip_spans, edits);

    return TextEdits::Apply(source_code, deduplicate(std::move(edits)));
}
