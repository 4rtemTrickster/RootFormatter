#include "SpacingCommon.h"

#include <cctype>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "tree_sitter/api.h"

#include "TS/NodeTypes.h"

namespace SpacingDetail
{

namespace
{

constexpr std::string_view PREPROC_PREFIX = "preproc";

bool is_editable_gap(const std::string& source, const std::size_t begin, const std::size_t end, const SpanSet& skip_spans)
{
    if (begin > end || end > source.size())
    {
        return false;
    }

    for (std::size_t i = begin; i < end; ++i)
    {
        if (!is_gap_space(source[i]))
        {
            return false;
        }
    }

    const auto start = static_cast<std::uint32_t>(begin);
    const auto last  = static_cast<std::uint32_t>(end == begin ? begin : end - 1);

    return skip_spans.count_containing(start) == 0
        && skip_spans.count_containing(last) == 0
        ;
}

// Character pairs that form a different token when joined.
bool would_merge_tokens(const char left, const char right)
{
    if (TS::is_identifier_char(left) && TS::is_identifier_char(right))
    {
        return true;
    }

    // pp-number: a digit and '.' merge into one numeric token.
    if ((std::isdigit(static_cast<unsigned char>(left)) != 0 && right == '.')
        || (left == '.' && std::isdigit(static_cast<unsigned char>(right)) != 0))
    {
        return true;
    }

    constexpr std::string_view MERGING_PAIRS[] =
    {
          "++", "--", "<<", ">>", "&&", "||", "==", "<=", ">=", "->", ">*", ".*"
        , "+=", "-=", "*=", "/=", "%=", "&=", "|=", "^=", "::", "//", "/*"
        , "..", "%:", "<:", ":>", "%>", "<%"
    };

    for (const std::string_view pair : MERGING_PAIRS)
    {
        if (pair[0] == left && pair[1] == right)
        {
            return true;
        }
    }

    return false;
}

}  // namespace

bool is_preproc_node(const std::string_view type)
{
    return type.substr(0, PREPROC_PREFIX.size()) == PREPROC_PREFIX;
}

bool is_preproc_container(const std::string_view type)
{
    return type.starts_with("preproc_if")
        || type.starts_with("preproc_else")
        || type.starts_with("preproc_elif");
}

bool is_atomic_token(const std::string_view type)
{
    // system_lib_string (<vector> of #include) is spacing-only: the indent
    // pass never sees it outside a preprocessor line.
    return TS::is_atomic_token(type) || type == SYSTEM_LIB_STRING;
}

bool is_gap_space(const char ch)
{
    return ch == ' ' || ch == '\t';
}

void add_gap_edit
(
      const std::string& source
    , const std::size_t begin
    , std::size_t end
    , const bool want_space
    , const SpanSet& skip_spans
    , std::vector<Edit>& edits
    , const bool merge_template_closers
)
{
    // A node can start inside the leading whitespace of the next token (a
    // missing child gets the position before the trivia): the gap must cover
    // the whole whitespace run, otherwise an existing space is duplicated
    // instead of normalized.
    while (end < source.size() && is_gap_space(source[end]))
    {
        ++end;
    }

    if (!is_editable_gap(source, begin, end, skip_spans))
    {
        return;
    }

    std::string text = want_space ? " " : "";

    // Joining must not change tokenization: a - -b must not become a--b.
    // An empty gap has nothing to join, so it is never turned into a space.
    if (!want_space && begin != end && begin > 0 && end < source.size()
        && would_merge_tokens(source[begin - 1], source[end])
        && !(merge_template_closers && source[begin - 1] == '>' && source[end] == '>'))
    {
        text = " ";
    }

    if (std::string_view(source.data() + begin, end - begin) == text)
    {
        return;
    }

    edits.push_back({begin, end, std::move(text)});
}

void add_prefix_gap_edit
(
      const std::string& source
    , const std::size_t open_position
    , const bool want_space
    , const SpanSet& skip_spans
    , std::vector<Edit>& edits
)
{
    std::size_t begin = open_position;
    while (begin > 0 && is_gap_space(source[begin - 1]))
    {
        --begin;
    }

    if (begin > 0 && TS::is_identifier_char(source[begin - 1]))
    {
        add_gap_edit(source, begin, open_position, want_space, skip_spans, edits);
    }
}

void add_operator_gap_edits
(
      const std::string& source
    , const TSNode op
    , const bool want_space
    , const SpanSet& skip_spans
    , std::vector<Edit>& edits
)
{
    const std::string_view op_type = ts_node_type(op);
    const bool angle = op_type == LESS || op_type == GREATER;

    const TSNode previous = ts_node_prev_sibling(op);
    if (!ts_node_is_null(previous))
    {
        add_gap_edit(source, ts_node_end_byte(previous), ts_node_start_byte(op), want_space || angle, skip_spans, edits);
    }

    const TSNode next = ts_node_next_sibling(op);
    if (!ts_node_is_null(next))
    {
        add_gap_edit(source, ts_node_end_byte(op), ts_node_start_byte(next), want_space || angle, skip_spans, edits);
    }
}

}  // namespace SpacingDetail
