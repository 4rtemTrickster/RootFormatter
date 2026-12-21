#include "Spacing.h"

#include <cctype>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <boost/range/algorithm/stable_sort.hpp>

#include "tree_sitter/api.h"

#include "TextEdits.h"
#include "TS/NodeUtils.h"
#include "TS/SpanSet.h"

namespace
{

using TS::SpanSet;
using TextEdits::Edit;

//////////////////////////////////////////////////////////////////////////////
// tree-sitter node types.
//////////////////////////////////////////////////////////////////////////////

constexpr const char* COMMENT            = "comment";
constexpr const char* STRING_LITERAL     = "string_literal";
constexpr const char* RAW_STRING_LITERAL = "raw_string_literal";
constexpr const char* CHAR_LITERAL       = "char_literal";
constexpr const char* STRING_CONTENT     = "string_content";
constexpr const char* RAW_STRING_CONTENT = "raw_string_content";
constexpr const char* SYSTEM_LIB_STRING  = "system_lib_string";

constexpr const char* BINARY_EXPRESSION              = "binary_expression";
constexpr const char* ASSIGNMENT_EXPRESSION          = "assignment_expression";
constexpr const char* CONDITIONAL_EXPRESSION         = "conditional_expression";
constexpr const char* OPTIONAL_PARAMETER_DECLARATION = "optional_parameter_declaration";
constexpr const char* INIT_DECLARATOR                = "init_declarator";
constexpr const char* ENUMERATOR                     = "enumerator";

constexpr const char* UNARY_EXPRESSION   = "unary_expression";
constexpr const char* POINTER_EXPRESSION = "pointer_expression";
constexpr const char* UPDATE_EXPRESSION  = "update_expression";

constexpr const char* FIELD_EXPRESSION     = "field_expression";
constexpr const char* QUALIFIED_IDENTIFIER = "qualified_identifier";

constexpr const char* FOR_STATEMENT            = "for_statement";
constexpr const char* FOR_RANGE_LOOP           = "for_range_loop";
constexpr const char* IF_STATEMENT             = "if_statement";
constexpr const char* WHILE_STATEMENT          = "while_statement";
constexpr const char* SWITCH_STATEMENT         = "switch_statement";
constexpr const char* DO_STATEMENT             = "do_statement";
constexpr const char* CATCH_CLAUSE             = "catch_clause";
constexpr const char* CONDITION_CLAUSE         = "condition_clause";
constexpr const char* PARENTHESIZED_EXPRESSION = "parenthesized_expression";
constexpr const char* PARAMETER_LIST           = "parameter_list";
constexpr const char* OPERATOR_NAME            = "operator_name";

constexpr const char* PARAMETER_DECLARATION          = "parameter_declaration";
constexpr const char* VARIADIC_PARAMETER_DECLARATION = "variadic_parameter_declaration";
constexpr const char* FUNCTION_DECLARATOR            = "function_declarator";
constexpr const char* ABSTRACT_FUNCTION_DECLARATOR   = "abstract_function_declarator";
constexpr const char* TRAILING_RETURN_TYPE           = "trailing_return_type";
constexpr const char* TYPE_DESCRIPTOR                = "type_descriptor";
constexpr const char* COMPOUND_STATEMENT             = "compound_statement";
constexpr const char* FUNCTION_DEFINITION            = "function_definition";
constexpr const char* CAST_EXPRESSION                = "cast_expression";
constexpr const char* SIZEOF_EXPRESSION              = "sizeof_expression";
constexpr const char* NEW_EXPRESSION                 = "new_expression";
constexpr const char* ALIAS_DECLARATION              = "alias_declaration";
constexpr const char* TYPE_DEFINITION                = "type_definition";
constexpr const char* DECLARATION                    = "declaration";
constexpr const char* FIELD_DECLARATION              = "field_declaration";

constexpr const char* POINTER_DECLARATOR            = "pointer_declarator";
constexpr const char* REFERENCE_DECLARATOR          = "reference_declarator";
constexpr const char* ABSTRACT_POINTER_DECLARATOR   = "abstract_pointer_declarator";
constexpr const char* ABSTRACT_REFERENCE_DECLARATOR = "abstract_reference_declarator";

constexpr const char* STAR    = "*";
constexpr const char* AMP     = "&";
constexpr const char* AMP_AMP = "&&";

constexpr const char* COMMA       = ",";
constexpr const char* OPEN_PAREN  = "(";
constexpr const char* CLOSE_PAREN = ")";
constexpr const char* OPEN_BRACE  = "{";
constexpr const char* CLOSE_BRACE = "}";

constexpr const char* TEMPLATE_ARGUMENT_LIST  = "template_argument_list";
constexpr const char* TEMPLATE_PARAMETER_LIST = "template_parameter_list";

constexpr const char* DOT            = ".";
constexpr const char* ARROW          = "->";
constexpr const char* SCOPE          = "::";
constexpr const char* LESS           = "<";
constexpr const char* GREATER        = ">";

constexpr std::string_view PREPROC_PREFIX = "preproc";

bool is_preproc_node(const std::string_view type)
{
    return type.substr(0, PREPROC_PREFIX.size()) == PREPROC_PREFIX;
}

// Container directives (#if/#ifdef/#else/#elif...): their body is regular code
// that gets formatted. Only the directive lines themselves are skipped.
bool is_preproc_container(const std::string_view type)
{
    return type.starts_with("preproc_if")
        || type.starts_with("preproc_else")
        || type.starts_with("preproc_elif");
}

// Tokens whose content the formatter must not change.
bool is_atomic_token(const std::string_view type)
{
    return type == COMMENT
        || type == STRING_LITERAL
        || type == RAW_STRING_LITERAL
        || type == CHAR_LITERAL
        || type == STRING_CONTENT
        || type == RAW_STRING_CONTENT
        || type == SYSTEM_LIB_STRING
        ;
}

//////////////////////////////////////////////////////////////////////////////
// Collecting spans that must not be touched.
//////////////////////////////////////////////////////////////////////////////

// Preprocessor directive lines in [begin, end): a line with '#' as the first
// non-space character, plus continuations ending with '\'.
void add_directive_line_spans
(
      const std::string_view source
    , const uint32_t begin
    , const uint32_t end
    , SpanSet& skip_spans
)
{
    std::size_t line_start = begin;
    bool in_directive = false;

    while (line_start < end)
    {
        std::size_t line_end = source.find('\n', line_start);
        if (line_end == std::string_view::npos || line_end > end)
        {
            line_end = end;
        }

        const std::string_view line = source.substr(line_start, line_end - line_start);
        const std::size_t first = line.find_first_not_of(" \t");

        const bool directive = in_directive || (first != std::string_view::npos && line[first] == '#');
        const bool continues = !line.empty() && line.back() == '\\';

        if (directive)
        {
            skip_spans.add({static_cast<uint32_t>(line_start), static_cast<uint32_t>(line_end)});
        }

        in_directive = directive && continues;

        if (line_end == end)
        {
            break;
        }

        line_start = line_end + 1;
    }
}

void collect_skip_spans(const std::string_view source, const TSNode root, SpanSet& skip_spans)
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

        if (is_atomic_token(type) || (is_preproc_node(type) && !is_preproc_container(type)))
        {
            skip_spans.add({ts_node_start_byte(node), ts_node_end_byte(node)});
            continue;
        }

        if (is_preproc_container(type))
        {
            add_directive_line_spans(source, ts_node_start_byte(node), ts_node_end_byte(node), skip_spans);
        }

        const uint32_t child_count = ts_node_child_count(node);
        for (uint32_t i = 0; i < child_count; ++i)
        {
            pending.push_back(ts_node_child(node, i));
        }
    }

    skip_spans.finalize();
}

//////////////////////////////////////////////////////////////////////////////
// Gap edits.
//////////////////////////////////////////////////////////////////////////////

bool is_gap_space(const char ch)
{
    return ch == ' ' || ch == '\t';
}

bool is_identifier_char(const char ch)
{
    const unsigned char value = static_cast<unsigned char>(ch);
    return std::isalnum(value) != 0 || value == '_';
}

// The gap consists only of horizontal spaces and does not touch
// the content of atomic tokens or the preprocessor.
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
    if (is_identifier_char(left) && is_identifier_char(right))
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

// Adds an edit for the gap [begin, end): exactly one space or nothing.
// Text that already matches the target gets no edit.
// merge_template_closers permits joining '>' + '>' inside template angle
// brackets: tree-sitter-cpp lexes ">>" there as two closing '>' tokens,
// and C++11 and later accept it.
void add_gap_edit
(
      const std::string& source
    , const std::size_t begin
    , const std::size_t end
    , const bool want_space
    , const SpanSet& skip_spans
    , std::vector<Edit>& edits
    , const bool merge_template_closers = false
)
{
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

// Normalizes the gap right before the token at open_position. Only the space
// next to the name is changed: if a comment sits in between (the character
// before the gap is not part of a name), the gap after it is left alone.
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

    if (begin > 0 && is_identifier_char(source[begin - 1]))
    {
        add_gap_edit(source, begin, open_position, want_space, skip_spans, edits);
    }
}

// Normalizes gaps around a single operator.
// Angle brackets keep a space when compacting: a < b > c must not
// turn into the potentially ambiguous a<b>c.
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

//////////////////////////////////////////////////////////////////////////////
// Commas and semicolons in the for header.
//////////////////////////////////////////////////////////////////////////////

bool is_closing_token(const std::string_view type)
{
    return type == ")" || type == "]" || type == "}";
}

bool is_block_node(const std::string_view type)
{
    return type == "compound_statement"
        || type == "field_declaration_list"
        || type == "declaration_list"
        || type == "enumerator_list"
        ;
}

// A semicolon belongs to the for header, not to a nested construct
// (e.g. a lambda body in the header): walk up from the token to for_statement.
bool is_header_separator(const TSNode for_node, const uint32_t position)
{
    for (TSNode node = TS::find_node_at(for_node, position); !ts_node_is_null(node); node = ts_node_parent(node))
    {
        if (ts_node_eq(node, for_node))
        {
            return true;
        }

        if (is_block_node(ts_node_type(node)))
        {
            return false;
        }
    }

    return false;
}

void collect_for_semicolon_edits
(
      const std::string& source
    , const TSNode node
    , const bool want_space
    , const SpanSet& skip_spans
    , std::vector<Edit>& edits
);

void collect_comma_edits
(
      const std::string& source
    , const TSNode root
    , const bool want_space
    , const SpanSet& skip_spans
    , std::vector<Edit>& edits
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

        if (is_atomic_token(type) || (is_preproc_node(type) && !is_preproc_container(type)))
        {
            continue;
        }

        if (type == FOR_STATEMENT)
        {
            collect_for_semicolon_edits(source, node, want_space, skip_spans, edits);
        }

        // operator, contains a comma as part of its name: do not touch.
        const bool inside_operator_name = type == OPERATOR_NAME;

        const uint32_t child_count = ts_node_child_count(node);
        for (uint32_t i = 0; i < child_count; ++i)
        {
            const TSNode child = ts_node_child(node, i);

            if (ts_node_is_named(child) || inside_operator_name)
            {
                continue;
            }

            if (std::string_view(ts_node_type(child)) != COMMA)
            {
                continue;
            }

            const TSNode previous = ts_node_prev_sibling(child);
            if (!ts_node_is_null(previous))
            {
                add_gap_edit(source, ts_node_end_byte(previous), ts_node_start_byte(child), false, skip_spans, edits);
            }

            const TSNode next = ts_node_next_sibling(child);
            if (!ts_node_is_null(next))
            {
                const bool space = want_space && !is_closing_token(ts_node_type(next));
                add_gap_edit(source, ts_node_end_byte(child), ts_node_start_byte(next), space, skip_spans, edits);
            }
        }

        const uint32_t named_count = ts_node_named_child_count(node);
        for (uint32_t i = 0; i < named_count; ++i)
        {
            pending.push_back(ts_node_named_child(node, i));
        }
    }
}

// For header semicolons: a space after (unless followed by ';' or ')'),
// nothing before. The header is bounded by the for_statement parens.
void collect_for_semicolon_edits
(
      const std::string& source
    , const TSNode node
    , const bool want_space
    , const SpanSet& skip_spans
    , std::vector<Edit>& edits
)
{
    std::optional<std::size_t> header_begin;
    std::optional<std::size_t> header_end;

    const uint32_t child_count = ts_node_child_count(node);
    for (uint32_t i = 0; i < child_count; ++i)
    {
        const TSNode child = ts_node_child(node, i);
        if (ts_node_is_named(child))
        {
            continue;
        }

        const std::string_view type = ts_node_type(child);

        if (!header_begin && type == OPEN_PAREN)
        {
            header_begin = ts_node_end_byte(child);
        }
        else if (header_begin && type == CLOSE_PAREN)
        {
            header_end = ts_node_start_byte(child);
        }
    }

    if (!header_begin || !header_end || *header_begin >= *header_end)
    {
        return;
    }

    for (std::size_t position = *header_begin; position < *header_end; ++position)
    {
        if (source[position] != ';')
        {
            continue;
        }

        if (skip_spans.count_containing(static_cast<std::uint32_t>(position)) > 0)
        {
            continue;
        }

        if (!is_header_separator(node, static_cast<std::uint32_t>(position)))
        {
            continue;
        }

        std::size_t begin = position;
        while (begin > *header_begin && is_gap_space(source[begin - 1]))
        {
            --begin;
        }
        add_gap_edit(source, begin, position, false, skip_spans, edits);

        std::size_t end = position + 1;
        while (end < *header_end && is_gap_space(source[end]))
        {
            ++end;
        }

        const char next = end < source.size() ? source[end] : '\0';
        const bool closer = next == ';' || next == ')' || next == '}';
        add_gap_edit(source, position + 1, end, want_space && !closer, skip_spans, edits);
    }
}

//////////////////////////////////////////////////////////////////////////////
// Tree traversal.
//////////////////////////////////////////////////////////////////////////////

bool is_operator_node(const std::string_view type)
{
    return type == BINARY_EXPRESSION
        || type == ASSIGNMENT_EXPRESSION
        || type == CONDITIONAL_EXPRESSION
        || type == OPTIONAL_PARAMETER_DECLARATION
        || type == INIT_DECLARATOR
        || type == ENUMERATOR
        ;
}

// The operator sticks to its operand: !x, -x, *p, &x, ++i, i--.
void collect_attached_operator_edits
(
      const std::string& source
    , const TSNode node
    , const SpanSet& skip_spans
    , std::vector<Edit>& edits
)
{
    const uint32_t child_count = ts_node_child_count(node);
    for (uint32_t i = 0; i < child_count; ++i)
    {
        const TSNode child = ts_node_child(node, i);

        if (ts_node_is_named(child))
        {
            continue;
        }

        const TSNode previous = ts_node_prev_sibling(child);
        if (!ts_node_is_null(previous))
        {
            add_gap_edit(source, ts_node_end_byte(previous), ts_node_start_byte(child), false, skip_spans, edits);
        }

        const TSNode next = ts_node_next_sibling(child);
        if (!ts_node_is_null(next))
        {
            add_gap_edit(source, ts_node_end_byte(child), ts_node_start_byte(next), false, skip_spans, edits);
        }
    }
}

// Member access and scope without spaces: a.b, p->x, A::b.
void collect_member_access_edits
(
      const std::string& source
    , const TSNode node
    , const SpanSet& skip_spans
    , std::vector<Edit>& edits
)
{
    const uint32_t child_count = ts_node_child_count(node);
    for (uint32_t i = 0; i < child_count; ++i)
    {
        const TSNode child = ts_node_child(node, i);

        if (ts_node_is_named(child))
        {
            continue;
        }

        const std::string_view type = ts_node_type(child);
        if (type != DOT && type != ARROW && type != SCOPE)
        {
            continue;
        }

        const TSNode previous = ts_node_prev_sibling(child);
        if (!ts_node_is_null(previous))
        {
            add_gap_edit(source, ts_node_end_byte(previous), ts_node_start_byte(child), false, skip_spans, edits);
        }

        const TSNode next = ts_node_next_sibling(child);
        if (!ts_node_is_null(next))
        {
            add_gap_edit(source, ts_node_end_byte(child), ts_node_start_byte(next), false, skip_spans, edits);
        }
    }
}

void collect_operator_edits
(
      const std::string& source
    , const TSNode root
    , const bool want_space
    , const SpanSet& skip_spans
    , std::vector<Edit>& edits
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

        if (is_atomic_token(type) || (is_preproc_node(type) && !is_preproc_container(type)))
        {
            continue;
        }

        if (is_operator_node(type))
        {
            const uint32_t child_count = ts_node_child_count(node);
            for (uint32_t i = 0; i < child_count; ++i)
            {
                const TSNode child = ts_node_child(node, i);

                if (!ts_node_is_named(child))
                {
                    add_operator_gap_edits(source, child, want_space, skip_spans, edits);
                }
            }
        }
        else if (type == UNARY_EXPRESSION || type == POINTER_EXPRESSION || type == UPDATE_EXPRESSION)
        {
            collect_attached_operator_edits(source, node, skip_spans, edits);
        }
        else if (type == FIELD_EXPRESSION || type == QUALIFIED_IDENTIFIER)
        {
            collect_member_access_edits(source, node, skip_spans, edits);
        }

        const uint32_t child_count = ts_node_child_count(node);
        for (uint32_t i = 0; i < child_count; ++i)
        {
            pending.push_back(ts_node_child(node, i));
        }
    }
}

//////////////////////////////////////////////////////////////////////////////
// Keyword parens.
//////////////////////////////////////////////////////////////////////////////

// Position of '(' in a control statement header: a direct child
// (for, catch) or the first token of condition_clause / parenthesized_expression
// (if, while, switch, do-while).
std::optional<std::size_t> find_header_open_paren(const TSNode node)
{
    const uint32_t child_count = ts_node_child_count(node);
    for (uint32_t i = 0; i < child_count; ++i)
    {
        const TSNode child = ts_node_child(node, i);
        const std::string_view type = ts_node_type(child);

        if (!ts_node_is_named(child))
        {
            if (type == OPEN_PAREN)
            {
                return ts_node_start_byte(child);
            }

            continue;
        }

        if (type != CONDITION_CLAUSE && type != PARENTHESIZED_EXPRESSION && type != PARAMETER_LIST)
        {
            continue;
        }

        const uint32_t inner_count = ts_node_child_count(child);
        for (uint32_t j = 0; j < inner_count; ++j)
        {
            const TSNode inner = ts_node_child(child, j);

            if (!ts_node_is_named(inner) && std::string_view(ts_node_type(inner)) == OPEN_PAREN)
            {
                return ts_node_start_byte(inner);
            }
        }
    }

    return std::nullopt;
}

bool is_keyword_paren_node(const std::string_view type)
{
    return type == IF_STATEMENT
        || type == FOR_STATEMENT
        || type == FOR_RANGE_LOOP
        || type == WHILE_STATEMENT
        || type == SWITCH_STATEMENT
        || type == DO_STATEMENT
        || type == CATCH_CLAUSE
        ;
}

void collect_keyword_paren_edits
(
      const std::string& source
    , const TSNode root
    , const bool want_space
    , const SpanSet& skip_spans
    , std::vector<Edit>& edits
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

        if (is_atomic_token(type) || (is_preproc_node(type) && !is_preproc_container(type)))
        {
            continue;
        }

        if (is_keyword_paren_node(type))
        {
            const std::optional<std::size_t> open = find_header_open_paren(node);

            if (open)
            {
                add_prefix_gap_edit(source, *open, want_space, skip_spans, edits);
            }
        }

        const uint32_t child_count = ts_node_child_count(node);
        for (uint32_t i = 0; i < child_count; ++i)
        {
            pending.push_back(ts_node_child(node, i));
        }
    }
}

//////////////////////////////////////////////////////////////////////////////
// Bracket pairs: (), {} and template <>.
//////////////////////////////////////////////////////////////////////////////

// A comma (and, next to round parentheses, a semicolon) hugs the bracket:
// its own pass owns the gap, so padding next to it would fight that pass
// (and break idempotency). The check looks at the source text: error
// recovery may wrap the delimiter in an ERROR node, so the token type is
// not reliable.
bool is_hugging_delimiter(const char ch, const bool semicolon_hugs)
{
    return ch == ',' || (semicolon_hugs && ch == ';');
}

bool hugging_delimiter_before(const std::string& source, std::size_t position, const bool semicolon_hugs)
{
    while (position > 0 && is_gap_space(source[position - 1]))
    {
        --position;
    }

    return position > 0 && is_hugging_delimiter(source[position - 1], semicolon_hugs);
}

bool hugging_delimiter_after(const std::string& source, std::size_t position, const bool semicolon_hugs)
{
    while (position < source.size() && is_gap_space(source[position]))
    {
        ++position;
    }

    return position < source.size() && is_hugging_delimiter(source[position], semicolon_hugs);
}

// Pads or collapses the gaps right inside one bracket pair of the node:
// f( a ) <-> f(a), { a } <-> {a}, < a > <-> <a>.
// Empty pairs are governed by a separate setting.
void collect_pair_edits
(
      const std::string& source
    , const TSNode node
    , const std::string_view open_type
    , const std::string_view close_type
    , const std::optional<bool> inside
    , const std::optional<bool> inside_empty
    , const bool semicolon_hugs
    , const bool merge_template_closers
    , const SpanSet& skip_spans
    , std::vector<Edit>& edits
)
{
    const uint32_t child_count = ts_node_child_count(node);
    for (uint32_t i = 0; i < child_count; ++i)
    {
        const TSNode child = ts_node_child(node, i);

        if (ts_node_is_named(child) || ts_node_is_missing(child))
        {
            continue;
        }

        const std::string_view child_type = ts_node_type(child);

        if (child_type == open_type)
        {
            const TSNode next = ts_node_next_sibling(child);
            if (!ts_node_is_null(next) && !ts_node_is_missing(next) && inside
                && std::string_view(ts_node_type(next)) != close_type
                && !hugging_delimiter_after(source, ts_node_end_byte(child), semicolon_hugs))
            {
                add_gap_edit(source, ts_node_end_byte(child), ts_node_start_byte(next), *inside, skip_spans, edits);
            }
        }
        else if (child_type == close_type)
        {
            const TSNode previous = ts_node_prev_sibling(child);
            if (ts_node_is_null(previous) || ts_node_is_missing(previous))
            {
                continue;
            }

            // For an empty pair the gap is handled here, once.
            const bool empty = std::string_view(ts_node_type(previous)) == open_type;

            if (!empty && hugging_delimiter_before(source, ts_node_start_byte(child), semicolon_hugs))
            {
                continue;
            }

            const std::optional<bool> want = empty ? inside_empty : inside;

            if (want)
            {
                add_gap_edit(source, ts_node_end_byte(previous), ts_node_start_byte(child), *want, skip_spans, edits, merge_template_closers);
            }
        }
    }
}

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

// Walks the tree and applies the rule to every bracket pair it governs:
// all round parentheses (except operator()), all curly braces, or only
// template angle brackets.
void collect_bracket_edits
(
      const std::string& source
    , const TSNode root
    , const BracketRule& rule
    , const SpanSet& skip_spans
    , std::vector<Edit>& edits
)
{
    if (!rule.inside && !rule.inside_empty)
    {
        return;
    }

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

        if (is_atomic_token(type) || (is_preproc_node(type) && !is_preproc_container(type)))
        {
            continue;
        }

        switch (rule.kind)
        {
        case BracketKind::Paren:
            // The parens of operator() belong to the operator name: do not touch.
            if (type != OPERATOR_NAME)
            {
                collect_pair_edits(source, node, OPEN_PAREN, CLOSE_PAREN, rule.inside, rule.inside_empty, true, false, skip_spans, edits);
            }
            break;
        case BracketKind::Brace:
            collect_pair_edits(source, node, OPEN_BRACE, CLOSE_BRACE, rule.inside, rule.inside_empty, false, false, skip_spans, edits);
            break;
        case BracketKind::Angle:
            // Only template lists: '<' and '>' of comparisons and of
            // operator< are left to the operator pass.
            if (type == TEMPLATE_ARGUMENT_LIST || type == TEMPLATE_PARAMETER_LIST)
            {
                collect_pair_edits(source, node, LESS, GREATER, rule.inside, rule.inside_empty, true, true, skip_spans, edits);
            }
            break;
        }

        const uint32_t child_count = ts_node_child_count(node);
        for (uint32_t i = 0; i < child_count; ++i)
        {
            pending.push_back(ts_node_child(node, i));
        }
    }
}

//////////////////////////////////////////////////////////////////////////////
// Space before the template angle bracket.
//////////////////////////////////////////////////////////////////////////////

// Normalizes the gap between a template name (or the 'template' keyword) and
// the opening '<' of one template list: vector <int> <-> vector<int>,
// template <typename T> <-> template<typename T>.
void collect_template_list_prefix_edit
(
      const std::string& source
    , const TSNode list
    , const bool want_space
    , const SpanSet& skip_spans
    , std::vector<Edit>& edits
)
{
    const uint32_t child_count = ts_node_child_count(list);
    for (uint32_t i = 0; i < child_count; ++i)
    {
        const TSNode open = ts_node_child(list, i);

        if (ts_node_is_named(open) || ts_node_is_missing(open)
            || std::string_view(ts_node_type(open)) != LESS)
        {
            continue;
        }

        add_prefix_gap_edit(source, ts_node_start_byte(open), want_space, skip_spans, edits);

        // '<' opens the list exactly once: the remaining angle brackets
        // belong to the inside pass.
        break;
    }
}

// Only template lists are governed: '<' of a comparison, of operator< or of
// an #include is left to its own pass.
void collect_template_prefix_edits
(
      const std::string& source
    , const TSNode root
    , const bool want_space
    , const SpanSet& skip_spans
    , std::vector<Edit>& edits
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

        if (is_atomic_token(type) || (is_preproc_node(type) && !is_preproc_container(type)))
        {
            continue;
        }

        if (type == TEMPLATE_ARGUMENT_LIST || type == TEMPLATE_PARAMETER_LIST)
        {
            collect_template_list_prefix_edit(source, node, want_space, skip_spans, edits);
        }

        const uint32_t child_count = ts_node_child_count(node);
        for (uint32_t i = 0; i < child_count; ++i)
        {
            pending.push_back(ts_node_child(node, i));
        }
    }
}

//////////////////////////////////////////////////////////////////////////////
// Pointer and reference modifiers of declarators.
//////////////////////////////////////////////////////////////////////////////

bool is_modifier_token(const std::string_view type)
{
    return type == STAR || type == AMP || type == AMP_AMP;
}

bool is_modifier_declarator(const std::string_view type)
{
    return type == POINTER_DECLARATOR
        || type == REFERENCE_DECLARATOR
        || type == ABSTRACT_POINTER_DECLARATOR
        || type == ABSTRACT_REFERENCE_DECLARATOR;
}

bool is_parameter_declaration(const std::string_view type)
{
    return type == PARAMETER_DECLARATION
        || type == OPTIONAL_PARAMETER_DECLARATION
        || type == VARIADIC_PARAMETER_DECLARATION;
}

// The declarator carries a function type (int& f(), operator int&()): the
// modifier belongs to a return type.
bool contains_function_declarator(const TSNode node)
{
    std::vector<TSNode> pending{node};

    while (!pending.empty())
    {
        const TSNode current = pending.back();
        pending.pop_back();

        const std::string_view type = ts_node_type(current);

        if (type == FUNCTION_DECLARATOR || type == ABSTRACT_FUNCTION_DECLARATOR)
        {
            return true;
        }

        const uint32_t child_count = ts_node_child_count(current);
        for (uint32_t i = 0; i < child_count; ++i)
        {
            pending.push_back(ts_node_child(current, i));
        }
    }

    return false;
}

/**
 * @brief Semantic location of a modifier, by the nearest meaningful ancestor.
 */
enum class ModifierContext
{
    None,
    Variables,
    Parameters,
    ReturnType,
};

ModifierContext modifier_context(const TSNode node)
{
    for (TSNode current = ts_node_parent(node); !ts_node_is_null(current); current = ts_node_parent(current))
    {
        const std::string_view type = ts_node_type(current);

        if (is_parameter_declaration(type))
        {
            return ModifierContext::Parameters;
        }

        if (type == TRAILING_RETURN_TYPE)
        {
            return ModifierContext::ReturnType;
        }

        // A cast, sizeof, new-expression or alias type: no readable location.
        if (type == CAST_EXPRESSION || type == SIZEOF_EXPRESSION || type == NEW_EXPRESSION
            || type == ALIAS_DECLARATION || type == TYPE_DEFINITION)
        {
            return ModifierContext::None;
        }

        if (type == TYPE_DESCRIPTOR)
        {
            const TSNode parent = ts_node_parent(current);

            if (!ts_node_is_null(parent) && std::string_view(ts_node_type(parent)) == TRAILING_RETURN_TYPE)
            {
                return ModifierContext::ReturnType;
            }

            // Otherwise keep climbing: a template argument type belongs to its
            // declaration, while a cast/sizeof/alias type is rejected above.
            continue;
        }

        // Inside a function body. Declarations of the body are met earlier in
        // the walk, so only expressions and lambdas reach this boundary.
        if (type == COMPOUND_STATEMENT)
        {
            return ModifierContext::None;
        }

        // The nearest enclosing declaration decides: int& f() wraps the
        // function declarator, so the function is a descendant, not an
        // ancestor (unlike a function pointer variable).
        if (type == DECLARATION || type == FIELD_DECLARATION || type == FOR_RANGE_LOOP || type == FUNCTION_DEFINITION)
        {
            return contains_function_declarator(node) ? ModifierContext::ReturnType : ModifierContext::Variables;
        }
    }

    return ModifierContext::None;
}

TypeModifierSpacing context_style(const TypeModifierSpacingSettings& settings, const ModifierContext context)
{
    switch (context)
    {
    case ModifierContext::Variables:
        return settings.variables;
    case ModifierContext::Parameters:
        return settings.parameters;
    case ModifierContext::ReturnType:
        return settings.return_type;
    case ModifierContext::None:
        break;
    }

    return TypeModifierSpacing::Keep;
}

// Normalizes the two gaps next to one modifier token:
//   before: none (Left) or one space (Middle, Right)
//   after:  one space (Left, Middle) or none (Right)
// Only gaps between the modifier and a named token are touched: gaps next to
// punctuation belong to the bracket, comma or operator passes.

// First and last leaf tokens of a subtree.
TSNode first_token(TSNode node)
{
    while (ts_node_child_count(node) > 0)
    {
        node = ts_node_child(node, 0);
    }

    return node;
}

TSNode last_token(TSNode node)
{
    while (ts_node_child_count(node) > 0)
    {
        node = ts_node_child(node, ts_node_child_count(node) - 1);
    }

    return node;
}

// The closest tokens in source order: the modifier may be wrapped in
// declarator nodes (e.g. init_declarator), so the search climbs to the
// enclosing nodes until a sibling is found.
std::optional<TSNode> previous_token(const TSNode node)
{
    for (TSNode current = node; !ts_node_is_null(current); current = ts_node_parent(current))
    {
        const TSNode previous = ts_node_prev_sibling(current);

        if (!ts_node_is_null(previous))
        {
            return last_token(previous);
        }
    }

    return std::nullopt;
}

std::optional<TSNode> next_token(const TSNode node)
{
    for (TSNode current = node; !ts_node_is_null(current); current = ts_node_parent(current))
    {
        const TSNode next = ts_node_next_sibling(current);

        if (!ts_node_is_null(next))
        {
            return first_token(next);
        }
    }

    return std::nullopt;
}

// Tokens whose gap before a modifier is owned by another pass (brackets,
// commas, scope resolution) or must not be joined (comments): in these
// positions there is no type on the left to attach the modifier to.
bool blocks_gap_before(const std::string_view type)
{
    return type == OPEN_PAREN
        || type == COMMA
        || type == SCOPE
        || type == COMMENT
        || type == LESS
        || type == "="
        || type == "?"
        || type == ":"
        || type == ";"
        || type == "{"
        || type == "}"
        || type == "["
        || type == "]";
}

// Same for the gap after a modifier: next to these tokens no space is added
// or removed (vector<int*>, f(int&), int *a, b).
bool blocks_gap_after(const std::string_view type)
{
    return type == OPEN_PAREN
        || type == CLOSE_PAREN
        || type == COMMA
        || type == COMMENT
        || type == GREATER
        || type == "="
        || type == ":"
        || type == ";"
        || type == "{"
        || type == "}"
        || type == "["
        || type == "]";
}

void collect_modifier_gap_edits
(
      const std::string& source
    , const TSNode node
    , const TypeModifierSpacing style
    , const SpanSet& skip_spans
    , std::vector<Edit>& edits
)
{
    if (style == TypeModifierSpacing::Keep)
    {
        return;
    }

    TSNode modifier{};
    const uint32_t child_count = ts_node_child_count(node);
    for (uint32_t i = 0; i < child_count; ++i)
    {
        const TSNode child = ts_node_child(node, i);

        if (!ts_node_is_named(child) && is_modifier_token(ts_node_type(child)))
        {
            modifier = child;
            break;
        }
    }

    if (ts_node_is_null(modifier))
    {
        return;
    }

    const std::optional<TSNode> before = previous_token(modifier);
    const std::optional<TSNode> after = next_token(modifier);

    // The style relates the modifier to a type on the left and a name on the
    // right. Without a type on the left (after '(' or ',') it attaches to the
    // name: int (*fp)(int), int *a, *b.
    const bool type_on_the_left = before && !blocks_gap_before(ts_node_type(*before));

    if (type_on_the_left)
    {
        // Chained modifiers stay together: int*& x, not int* & x.
        const bool chain = is_modifier_token(ts_node_type(*before));
        const bool want_space = !chain && style != TypeModifierSpacing::Left;

        add_gap_edit(source, ts_node_end_byte(*before), ts_node_start_byte(modifier), want_space, skip_spans, edits);
    }

    if (after && !blocks_gap_after(ts_node_type(*after)))
    {
        const bool chain = is_modifier_token(ts_node_type(*after));
        const bool want_space = type_on_the_left && !chain && style != TypeModifierSpacing::Right;

        add_gap_edit(source, ts_node_end_byte(modifier), ts_node_start_byte(*after), want_space, skip_spans, edits);
    }
}

void collect_type_modifier_edits
(
      const std::string& source
    , const TSNode root
    , const TypeModifierSpacingSettings& settings
    , const SpanSet& skip_spans
    , std::vector<Edit>& edits
)
{
    if (!settings.has_value())
    {
        return;
    }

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

        if (is_atomic_token(type) || (is_preproc_node(type) && !is_preproc_container(type)))
        {
            continue;
        }

        if (is_modifier_declarator(type))
        {
            collect_modifier_gap_edits(source, node, context_style(settings, modifier_context(node)), skip_spans, edits);
        }

        const uint32_t child_count = ts_node_child_count(node);
        for (uint32_t i = 0; i < child_count; ++i)
        {
            pending.push_back(ts_node_child(node, i));
        }
    }
}

//////////////////////////////////////////////////////////////////////////////
// Edit deduplication.
//////////////////////////////////////////////////////////////////////////////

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
    collect_skip_spans(source_code, root, skip_spans);

    // Bracket padding never touches gaps owned by the comma/semicolon pass.
    collect_bracket_edits
    (
          source_code
        , root
        , {BracketKind::Paren, settings.inside_parentheses(), settings.inside_empty_parentheses()}
        , skip_spans
        , edits
    );

    collect_bracket_edits
    (
          source_code
        , root
        , {BracketKind::Brace, settings.inside_braces(), settings.inside_empty_braces()}
        , skip_spans
        , edits
    );

    collect_bracket_edits
    (
          source_code
        , root
        , {BracketKind::Angle, settings.inside_angle_brackets(), settings.inside_empty_angle_brackets()}
        , skip_spans
        , edits
    );

    if (settings.before_angle_brackets().has_value())
    {
        collect_template_prefix_edits(source_code, root, *settings.before_angle_brackets(), skip_spans, edits);
    }

    if (settings.around_operators().has_value())
    {
        collect_operator_edits(source_code, root, *settings.around_operators(), skip_spans, edits);
    }

    if (settings.after_comma().has_value())
    {
        collect_comma_edits(source_code, root, *settings.after_comma(), skip_spans, edits);
    }

    if (settings.before_keyword_parens().has_value())
    {
        collect_keyword_paren_edits(source_code, root, *settings.before_keyword_parens(), skip_spans, edits);
    }

    collect_type_modifier_edits(source_code, root, settings.type_modifiers(), skip_spans, edits);

    return TextEdits::Apply(source_code, deduplicate(std::move(edits)));
}


