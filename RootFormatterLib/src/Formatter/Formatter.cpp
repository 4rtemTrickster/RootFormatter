#include "Formatter.h"

#include <algorithm>
#include <boost/algorithm/cxx11/all_of.hpp>
#include <boost/algorithm/cxx11/any_of.hpp>
#include <boost/range/algorithm/binary_search.hpp>
#include <cstdint>
#include <exception>
#include <limits>
#include <optional>
#include <stdexcept>
#include <string_view>
#include <utility>
#include <vector>

#include "tree_sitter/api.h"

#include "BraceLayout.h"
#include "EndOfFile.h"
#include "IndentDetection.h"
#include "LineEndings.h"
#include "Spacing.h"
#include "TS/SpanSet.h"
#include "TS/Types.h"

extern "C" TSLanguage* tree_sitter_cpp();

namespace
{

using TS::ByteSpan;
using TS::SpanSet;

// tree-sitter node types.
constexpr const char* COMPOUND_STATEMENT     = "compound_statement";
constexpr const char* FIELD_DECLARATION_LIST = "field_declaration_list";
constexpr const char* DECLARATION_LIST       = "declaration_list";
constexpr const char* ENUMERATOR_LIST        = "enumerator_list";
constexpr const char* CASE_STATEMENT         = "case_statement";

constexpr const char* ARGUMENT_LIST            = "argument_list";
constexpr const char* PARAMETER_LIST           = "parameter_list";
constexpr const char* PARENTHESIZED_EXPRESSION = "parenthesized_expression";
constexpr const char* CONDITION_CLAUSE         = "condition_clause";
constexpr const char* INITIALIZER_LIST         = "initializer_list";
constexpr const char* FIELD_INITIALIZER_LIST   = "field_initializer_list";
constexpr const char* CONDITIONAL_EXPRESSION   = "conditional_expression";

constexpr const char* IF_STATEMENT    = "if_statement";
constexpr const char* FOR_STATEMENT   = "for_statement";
constexpr const char* WHILE_STATEMENT = "while_statement";
constexpr const char* DO_STATEMENT    = "do_statement";
constexpr const char* FOR_RANGE_LOOP  = "for_range_loop";
constexpr const char* ELSE_CLAUSE     = "else_clause";

constexpr const char* COMMENT            = "comment";
constexpr const char* STRING_LITERAL     = "string_literal";
constexpr const char* RAW_STRING_LITERAL = "raw_string_literal";
constexpr const char* CHAR_LITERAL       = "char_literal";
constexpr const char* STRING_CONTENT     = "string_content";
constexpr const char* RAW_STRING_CONTENT = "raw_string_content";
constexpr const char* PREPROC_ARG        = "preproc_arg";

constexpr const char* ACCESS_SPECIFIER = "access_specifier";
constexpr const char* PUBLIC           = "public";
constexpr const char* PRIVATE          = "private";
constexpr const char* PROTECTED        = "protected";

constexpr const char* NAMESPACE_DEFINITION = "namespace_definition";

// tree-sitter field names.
constexpr const char* CONSEQUENCE_FIELD = "consequence";
constexpr const char* ALTERNATIVE_FIELD = "alternative";
constexpr const char* BODY_FIELD        = "body";

constexpr const char* LINE_LEADING_WHITESPACE = " \t\r";
constexpr const char* ALL_WHITESPACE          = " \t\r\n";
constexpr const char* NEW_LINE                = "\n";
constexpr const char* CLOSING_BRACE_LINE      = "}\n";

TS::TreePtr parse_source(TSParser* const parser, const std::string& source_code)
{
    if (source_code.size() > static_cast<std::size_t>(std::numeric_limits<uint32_t>::max()))
    {
        throw std::runtime_error("Source file is too large");
    }

    TS::TreePtr tree = TS::TreePtr(ts_parser_parse_string
    (
          parser
        , nullptr // old_tree
        , source_code.c_str()
        , static_cast<uint32_t>(source_code.length())
    ));

    if (nullptr == tree)
    {
        throw std::runtime_error("Source code parsing error");
    }

    return tree;
}

TSNode child_by_field_name(const TSNode node, const char* field_name)
{
    const uint32_t field_name_length = static_cast<uint32_t>(std::string_view(field_name).size());

    return ts_node_child_by_field_name(node, field_name, field_name_length);
}

bool is_any_space(const char ch)
{
    return ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n';
}

// Copy of the settings with the indent style and size replaced: other fields are kept.
Settings with_indent(const Settings& settings, const IndentStyle style, const std::size_t size)
{
    return Settings
    (
          style
        , size
        , settings.brace_style()
        , settings.single_line_brace_style()
        , settings.line_ending()
        , settings.around_operators()
        , settings.after_comma()
        , settings.before_keyword_parens()
        , settings.inside_parentheses()
        , settings.inside_empty_parentheses()
        , settings.inside_braces()
        , settings.inside_empty_braces()
        , settings.inside_angle_brackets()
        , settings.inside_empty_angle_brackets()
        , settings.before_angle_brackets()
        , settings.type_modifiers()
        , settings.namespace_style()
        , settings.final_newline()
    );
}

// Starts of lines in formatted that were absent in original: their first token
// was not at the line start in the source. Apart from an opening brace moved
// before a trailing comment, the formatter preserves the sequence of
// non-whitespace characters, so lines align by it and all differences reduce to
// whitespace (brace and spacing passes change only that). The brace-comment
// swap can desynchronize the alignment of later lines: only the indent choice
// for inserted lines under NamespaceIndent Keep depends on this detection.
std::vector<std::size_t> detect_inserted_line_starts
(
      const std::string& original
    , const std::string& formatted
)
{
    std::vector<std::size_t> inserted;

    std::size_t source_cursor = 0;
    bool source_at_line_start = true;

    // Advances the source cursor through whitespace; a newline means
    // the start of a new source line.
    const auto skip_source_space = [&]()
    {
        while (source_cursor < original.size() && is_any_space(original[source_cursor]))
        {
            if (original[source_cursor] == '\n')
            {
                source_at_line_start = true;
            }

            ++source_cursor;
        }
    };

    std::size_t line_start = 0;
    while (line_start < formatted.size())
    {
        std::size_t line_end = formatted.find('\n', line_start);
        if (line_end == std::string::npos)
        {
            line_end = formatted.size();
        }

        std::size_t first = line_start;
        while (first < line_end && is_any_space(formatted[first]))
        {
            ++first;
        }

        if (first < line_end)
        {
            skip_source_space();

            if (!source_at_line_start)
            {
                inserted.push_back(line_start);
            }

            for (std::size_t pos = first; pos < line_end; ++pos)
            {
                const char ch = formatted[pos];
                if (is_any_space(ch))
                {
                    continue;
                }

                skip_source_space();

                if (source_cursor < original.size() && original[source_cursor] == ch)
                {
                    ++source_cursor;
                    source_at_line_start = false;
                }
            }
        }

        if (line_end == formatted.size())
        {
            break;
        }

        line_start = line_end + 1;
    }

    return inserted;
}

bool is_block_node(const std::string_view type)
{
    return type == COMPOUND_STATEMENT
        || type == FIELD_DECLARATION_LIST
        || type == DECLARATION_LIST
        || type == ENUMERATOR_LIST
        ;
}

// Tokens whose content the formatter must not change.
// string_content/raw_string_content appear separately only in
// unterminated literals (error recovery), but even then they must not change.
bool is_atomic_token(const std::string_view type)
{
    return type == COMMENT
        || type == STRING_LITERAL
        || type == RAW_STRING_LITERAL
        || type == CHAR_LITERAL
        || type == STRING_CONTENT
        || type == RAW_STRING_CONTENT
        ;
}

bool is_continuation_node(const std::string_view type)
{
    return type == ARGUMENT_LIST
        || type == PARAMETER_LIST
        || type == PARENTHESIZED_EXPRESSION
        || type == CONDITION_CLAUSE
        || type == INITIALIZER_LIST
        || type == FIELD_INITIALIZER_LIST
        || type == CONDITIONAL_EXPRESSION
        ;
}

// Unbraced if/for/while bodies also add one indent level.
void add_statement_body(const TSNode body, SpanSet& statement_spans)
{
    if (ts_node_is_null(body))
    {
        return;
    }

    if (std::string_view(ts_node_type(body)) == COMPOUND_STATEMENT)
    {
        return;
    }

    statement_spans.add({ts_node_start_byte(body), ts_node_end_byte(body)});
}

void collect_statement_body_spans(const TSNode node, SpanSet& statement_spans)
{
    const std::string_view type = ts_node_type(node);

    if (type == IF_STATEMENT)
    {
        add_statement_body(child_by_field_name(node, CONSEQUENCE_FIELD), statement_spans);

        const TSNode alternative = child_by_field_name(node, ALTERNATIVE_FIELD);

        if (!ts_node_is_null(alternative) && std::string_view(ts_node_type(alternative)) == ELSE_CLAUSE)
        {
            const uint32_t named_count = ts_node_named_child_count(alternative);
            for (uint32_t i = 0; i < named_count; ++i)
            {
                const TSNode child = ts_node_named_child(alternative, i);

                // else if: the nested if is traversed on its own, its body must not
                // get an extra level from else_clause.
                if (std::string_view(ts_node_type(child)) == IF_STATEMENT)
                {
                    continue;
                }

                add_statement_body(child, statement_spans);
            }
        }
        else
        {
            add_statement_body(alternative, statement_spans);
        }
    }
    else if (type == FOR_STATEMENT
          || type == WHILE_STATEMENT
          || type == DO_STATEMENT
          || type == FOR_RANGE_LOOP
    )
    {
        add_statement_body(child_by_field_name(node, BODY_FIELD), statement_spans);
    }
}

// case_statement as a block: the case label adds one body level, but a nested
// compound_statement inside case already adds its own. To avoid doubling,
// the case range is split around compound: the brace content gets
// exactly one level, the closing brace and following statements are correct.
void add_case_spans(const TSNode node, const ByteSpan span, SpanSet& block_spans)
{
    uint32_t cursor = span.start;

    const uint32_t child_count = ts_node_child_count(node);
    for (uint32_t i = 0; i < child_count; ++i)
    {
        const TSNode child = ts_node_child(node, i);

        if (std::string_view(ts_node_type(child)) != COMPOUND_STATEMENT)
        {
            continue;
        }

        const uint32_t child_start = ts_node_start_byte(child);

        if (cursor < child_start)
        {
            block_spans.add({cursor, child_start});
        }

        cursor = ts_node_end_byte(child);
    }

    if (cursor < span.end)
    {
        block_spans.add({cursor, span.end});
    }
}

// Access specifiers (public:/private:/protected:) add no extra indent
// level to the class body. Collected into a SpanSet upfront: per-line node
// lookup descends from the root and makes the pass quadratic.
void collect_access_specifier_spans(const TSNode node, SpanSet& access_specifier_spans)
{
    const std::string_view type = ts_node_type(node);

    if (type == ACCESS_SPECIFIER || type == PUBLIC || type == PRIVATE || type == PROTECTED)
    {
        access_specifier_spans.add({ts_node_start_byte(node), ts_node_end_byte(node)});
    }
}

void collect_spans
(
      const TSNode root
    , SpanSet&     block_spans
    , SpanSet&     statement_spans
    , SpanSet&     continuation_spans
    , SpanSet&     atomic_token_spans
    , SpanSet&     preproc_arg_spans
    , SpanSet&     namespace_spans
    , SpanSet&     access_specifier_spans
)
{
    // Explicit stack instead of recursion: deeply nested input must not crash
    // the process with a stack overflow.
    std::vector<TSNode> pending{root};

    while (!pending.empty())
    {
        const TSNode node = pending.back();
        pending.pop_back();

        if (ts_node_is_null(node)) { continue; }

        const std::string_view type = ts_node_type(node);
        const ByteSpan span{ts_node_start_byte(node), ts_node_end_byte(node)};

        if (is_atomic_token(type))
        {
            atomic_token_spans.add(span);
        }

        if (type == PREPROC_ARG)
        {
            preproc_arg_spans.add(span);
        }

        if (type == CASE_STATEMENT)
        {
            add_case_spans(node, span, block_spans);
        }
        else if (is_block_node(type))
        {
            block_spans.add(span);
        }
        else if (is_continuation_node(type))
        {
            continuation_spans.add(span);
        }

        if (type == NAMESPACE_DEFINITION)
        {
            namespace_spans.add(span);
        }

        collect_access_specifier_spans(node, access_specifier_spans);
        collect_statement_body_spans(node, statement_spans);

        const uint32_t child_count = ts_node_child_count(node);
        for (uint32_t i = 0; i < child_count; ++i)
        {
            pending.push_back(ts_node_child(node, i));
        }
    }
}

int count_continuation
(
      const SpanSet& plain_continuation_spans
    , const SpanSet& block_containing_continuation_spans
    , const SpanSet& block_spans
    , const uint32_t position
)
{
    // Plain continuation spans contain no nested blocks and cannot be
    // overlapped by them: count their boundaries with binary search. count_covering, not
    // count_containing: a line may start exactly at the first character
    // of a construct (e.g. the ':' of a constructor initializer list).
    int count = plain_continuation_spans.count_covering(position);

    // For spans with a block starting inside them (e.g. a lambda body
    // in an argument list), an exact per-position check is needed.
    for (const ByteSpan& span : block_containing_continuation_spans.spans())
    {
        if (!(span.start < position && position < span.end))
        {
            continue;
        }

        const bool superseded_by_block = boost::algorithm::any_of(block_spans.spans(),
        [&span, position](const ByteSpan& block)
        {
            return span.start < block.start && block.start < position && position < block.end;
        });

        if (!superseded_by_block)
        {
            ++count;
        }
    }

    return count;
}

int clamp_to_zero(const int value)
{
    return std::max(0, value);
}

// Indent level cap: on pathologically deep input the indent
// grows linearly with depth and makes the output quadratic. The cap
// keeps the output readable and linear in size.
constexpr int MAX_INDENT_LEVELS = 100;

// Indent text for the given nesting level count.
// indent_size sets the characters per level for both styles:
// 2 with spaces means two spaces, 2 with tabs means two tabs.
std::string make_indent(const int levels, const Settings& settings)
{
    if (levels <= 0) { return {}; }

    const std::size_t indent_length = static_cast<std::size_t>(std::min(levels, MAX_INDENT_LEVELS)) * settings.indent_size();
    const char fill = settings.indent_style() == IndentStyle::Tabs ? '\t' : ' ';

    return std::string(indent_length, fill);
}

// The line is preserved as is (without the trailing CR), with an added LF.
std::string preserve_line(const std::string_view line)
{
    std::string_view preserved = line;
    if (!preserved.empty() && preserved.back() == '\r')
    {
        preserved.remove_suffix(1);
    }

    return std::string(preserved) + '\n';
}

// Last preserved line inside a namespace: its actual indent and
// computed level. Inserted lines get an indent offset
// relative to this baseline, so they match the surroundings whatever they are.
struct KeepBaseline
{
    std::string prefix;
    int level = 0;
    bool valid = false;
};

// Shifts the baseline indent by delta levels (in characters of the given style).
std::string shift_indent(const std::string& base, const int delta, const Settings& settings)
{
    const std::size_t unit = settings.indent_size();
    const char fill = settings.indent_style() == IndentStyle::Tabs ? '\t' : ' ';

    if (delta > 0)
    {
        return base + std::string(static_cast<std::size_t>(delta) * unit, fill);
    }

    if (delta < 0)
    {
        const std::size_t remove = static_cast<std::size_t>(-delta) * unit;
        return base.size() > remove ? base.substr(0, base.size() - remove) : std::string{};
    }

    return base;
}

std::string format_line
(
      const std::string_view line
    , const std::size_t line_offset
    , const SpanSet& block_spans
    , const SpanSet& statement_spans
    , const SpanSet& plain_continuation_spans
    , const SpanSet& block_containing_continuation_spans
    , const SpanSet& atomic_token_spans
    , const SpanSet& preproc_arg_spans
    , const SpanSet& namespace_spans
    , const SpanSet& access_specifier_spans
    , const std::vector<std::size_t>& inserted_line_starts
    , KeepBaseline& keep_baseline
    , const Settings& settings
    , const Settings& inserted_settings
)
{
    const std::size_t first = line.find_first_not_of(LINE_LEADING_WHITESPACE);
    const std::size_t first_offset = (std::string_view::npos == first) ? 0 : first;
    const uint32_t position = static_cast<uint32_t>(line_offset + first_offset);

    // Line start inside a string literal or comment: token
    // content (including indentation) must not change.
    if (atomic_token_spans.count_containing(position) > 0)
    {
        return preserve_line(line);
    }

    if (std::string_view::npos == first)
    {
        return NEW_LINE;
    }

    std::string_view content = line.substr(first);

    // Line end inside a token: trailing spaces are part of its content.
    std::size_t last = line.size() - 1;
    if (line[last] == '\r' && last > 0)
    {
        --last;
    }

    const uint32_t last_position = static_cast<uint32_t>(line_offset + last);
    const bool token_continues_after_line = atomic_token_spans.count_containing(last_position) > 0;

    while (!content.empty())
    {
        const char back = content.back();

        // CR is always normalized to LF: it marks a line end, not content.
        if (back == '\r')
        {
            content.remove_suffix(1);
            continue;
        }

        if (!token_continues_after_line && (back == ' ' || back == '\t'))
        {
            content.remove_suffix(1);
            continue;
        }

        break;
    }

    if (content.empty())
    {
        return NEW_LINE;
    }

    const bool inside_preproc_arg = preproc_arg_spans.count_covering(position) > 0;

    // Keep: indents are not recomputed, the original leading whitespace is kept.
    // Macro continuations are still preserved entirely, trailing spaces of
    // ordinary lines are removed.
    if (settings.indent_style() == IndentStyle::Keep)
    {
        if (inside_preproc_arg)
        {
            return preserve_line(line);
        }

        std::string result;
        result.reserve(line.size());
        result.append(line.data(), first);
        result.append(content);
        result.push_back('\n');
        return result;
    }

    // The line was created by the brace pass: it has no original indent, so
    // Keep cannot "preserve" it and such a line is formatted normally.
    const bool inserted_line = !inserted_line_starts.empty()
        && boost::range::binary_search(inserted_line_starts, line_offset);

    const bool keep_namespace = settings.namespace_style() == NamespaceStyle::Keep
                              && namespace_spans.count_containing(position) > 0;

    const char first_char = content.front();

    int depth = block_spans.count_containing(position) + statement_spans.count_covering(position);

    // Namespace indentation is disabled: blocks inside a namespace
    // definition are not counted.
    if (settings.namespace_style() == NamespaceStyle::NoIndent)
    {
        depth -= namespace_spans.count_containing(position);
    }

    int continuation = count_continuation(plain_continuation_spans, block_containing_continuation_spans, block_spans, position);

    if (first_char == ')' || first_char == ']' || first_char == '}')
    {
        continuation = clamp_to_zero(continuation - 1);
    }

    if (access_specifier_spans.count_covering(position) > 0)
    {
        --depth;
    }

    // Namespace Keep: keep the text indent, preserve the original leading whitespace.
    // Indentation inside a namespace block is not recomputed.
    if (keep_namespace && !inserted_line)
    {
        int preserved_depth = depth;
        if (first_char == '}' && block_spans.ends_at(position + 1))
        {
            --preserved_depth;
        }

        keep_baseline =
        {
              std::string(line.data(), first)
            , clamp_to_zero(preserved_depth) + continuation
            , true
        };

        std::string result;
        result.reserve(line.size());
        result.append(line.data(), first);
        result.append(content);
        result.push_back('\n');
        return result;
    }

    // Macro body continuation lines keep their original spaces even if
    // they start with '#' (stringization or a nested directive).
    if (inside_preproc_arg)
    {
        return preserve_line(line);
    }

    // Preprocessor directives always start at column zero.
    if (content.front() == '#')
    {
        return std::string(content) + '\n';
    }

    // For inserted lines inside a namespace under Keep, the indent character and size
    // come from the Normalize mechanism (text detection), not from the configuration:
    // other lines in this mode keep their original indent as is.
    const Settings& line_settings = (keep_namespace && inserted_line) ? inserted_settings : settings;

    // Indent of an inserted line inside a namespace under Keep: offset by the level
    // difference relative to the last preserved line.
    const auto make_line_prefix = [&](const int level) -> std::string
    {
        if (!keep_namespace)
        {
            return make_indent(level, line_settings);
        }

        std::string prefix = keep_baseline.valid
            ? shift_indent(keep_baseline.prefix, level - keep_baseline.level, line_settings)
            : make_indent(level, line_settings);

        keep_baseline = {prefix, level, true};
        return prefix;
    };

    // A line of closing braces only (possibly separated by spaces):
    // each one is printed at its level.
    const bool only_closing_braces = boost::algorithm::all_of(content, [](const char ch)
    {
        return ch == '}' || ch == ' ' || ch == '\t';
    });

    if (only_closing_braces)
    {
        std::string result;
        int brace_level = depth + continuation;

        for (std::size_t i = 0; i < content.size(); ++i)
        {
            if (content[i] != '}')
            {
                continue;
            }

            if (block_spans.ends_at(position + static_cast<uint32_t>(i) + 1))
            {
                --brace_level;
            }

            result += make_line_prefix(clamp_to_zero(brace_level)) + CLOSING_BRACE_LINE;
        }

        return result;
    }

    if (first_char == '}' && block_spans.ends_at(position + 1))
    {
        --depth;
    }

    const int indent_levels = clamp_to_zero(depth) + continuation;

    return make_line_prefix(indent_levels) + std::string(content) + '\n';
}

std::string format_cpp
(
      const TSNode root
    , const std::string& source_code
    , const Settings& settings
    , const LineEndings::DetectedEndings& detected_endings
    , const std::vector<std::size_t>& inserted_line_starts
    , const Settings& inserted_settings
)
{
    SpanSet block_spans;
    SpanSet statement_spans;
    SpanSet continuation_spans;
    SpanSet atomic_token_spans;
    SpanSet preproc_arg_spans;
    SpanSet namespace_spans;
    SpanSet access_specifier_spans;
    collect_spans(root, block_spans, statement_spans, continuation_spans, atomic_token_spans, preproc_arg_spans, namespace_spans, access_specifier_spans);
    block_spans.finalize();
    statement_spans.finalize();
    atomic_token_spans.finalize();
    preproc_arg_spans.finalize();
    namespace_spans.finalize();
    access_specifier_spans.finalize();

    // Continuation spans without nested blocks can be counted with binary search;
    // the rest (a lambda inside an argument list) need a per-position check.
    SpanSet plain_continuation_spans;
    SpanSet block_containing_continuation_spans;
    for (const ByteSpan& span : continuation_spans.spans())
    {
        if (block_spans.contains_start_in(span.start, span.end))
        {
            block_containing_continuation_spans.add(span);
        }
        else
        {
            plain_continuation_spans.add(span);
        }
    }

    plain_continuation_spans.finalize();
    block_containing_continuation_spans.finalize();

    std::string result;
    result.reserve(source_code.size());

    KeepBaseline keep_baseline;

    // Terminator of the last formatted line and whether the source ends
    // inside an atomic token: the final newline pass needs both.
    std::string_view eof_terminator = NEW_LINE;
    bool unterminated_token_tail = false;

    std::size_t line_start = 0;
    while (line_start < source_code.size())
    {
        std::size_t line_end = source_code.find('\n', line_start);
        if (std::string::npos == line_end)
        {
            line_end = source_code.size();
        }

        const std::string_view line(source_code.data() + line_start, line_end - line_start);

        std::string_view terminator = LineEndings::Terminator(line, detected_endings, settings.line_ending());

        // A newline inside an atomic token (raw string, multiline
        // comment) belongs to its content: preserve the original
        // ending so the literal value does not change.
        const auto newline_position = static_cast<uint32_t>(line_start + line.size());
        if (atomic_token_spans.count_containing(newline_position) > 0)
        {
            terminator = LineEndings::OwnTerminator(line);
        }

        std::string formatted_line = format_line
        (
              line
            , line_start
            , block_spans
            , statement_spans
            , plain_continuation_spans
            , block_containing_continuation_spans
            , atomic_token_spans
            , preproc_arg_spans
            , namespace_spans
            , access_specifier_spans
            , inserted_line_starts
            , keep_baseline
            , settings
            , inserted_settings
        );

        // Last line without a newline, ending inside
        // an atomic token (unterminated literal): '\n' is not appended,
        // otherwise the literal content changes.
        const bool unterminated_atomic_tail = line_end == source_code.size()
                                          && !source_code.empty()
                                          && source_code.back() != '\n'
                                          && atomic_token_spans.count_containing(static_cast<uint32_t>(source_code.size() - 1)) > 0;

        if (unterminated_atomic_tail && !formatted_line.empty() && formatted_line.back() == '\n')
        {
            formatted_line.pop_back();
        }

        unterminated_token_tail = unterminated_atomic_tail;

        if (!unterminated_atomic_tail)
        {
            eof_terminator = terminator;
        }

        result += LineEndings::Apply(std::move(formatted_line), terminator);

        if (line_end == source_code.size())
        {
            break;
        }

        line_start = line_end + 1;
    }

    // Final newline: the end of file is normalized after the line pass.
    // Trailing line breaks that belong to an atomic token (unterminated
    // literal or comment) are token content, so the end of file is left as is.
    std::size_t trailing_breaks_start = source_code.size();
    while (trailing_breaks_start > 0
        && (source_code[trailing_breaks_start - 1] == '\n' || source_code[trailing_breaks_start - 1] == '\r'))
    {
        --trailing_breaks_start;
    }

    const bool eof_breaks_inside_token = trailing_breaks_start < source_code.size()
        && atomic_token_spans.count_containing(static_cast<uint32_t>(trailing_breaks_start)) > 0;

    if (!unterminated_token_tail && !eof_breaks_inside_token)
    {
        result = EndOfFile::Apply(std::move(result), settings.final_newline(), eof_terminator);
    }

    return result;
}
}  // namespace

std::string Formatter::format(const std::string& source_code)
try
{
    if (std::string::npos == source_code.find_first_not_of(ALL_WHITESPACE))
    {
        return "";
    }

    if (source_code.size() > static_cast<std::size_t>(std::numeric_limits<uint32_t>::max()))
    {
        throw std::runtime_error("Source file is too large");
    }

    std::string formatted = source_code;

    const bool has_brace_passes = m_settings.brace_style()             != BraceStyle::Keep
                               || m_settings.single_line_brace_style() != BraceStyle::Keep
                               ;

    bool lines_inserted = false;

    if (has_brace_passes)
    {
        // Passes affect each other (single_line creates multiline blocks),
        // so repeat them until a fixed point.
        constexpr int MAX_BRACE_PASSES = 5;

        for (int pass = 0; pass < MAX_BRACE_PASSES; ++pass)
        {
            const std::string before = formatted;

            TS::TreePtr tree = parse_source(m_parser.get(), formatted);

            if (m_settings.brace_style() != BraceStyle::Keep)
            {
                BraceLayout::LayoutResult layout = BraceLayout::ApplyMultilineStyle
                (
                      formatted
                    , ts_tree_root_node(tree.get())
                    , m_settings.brace_style()
                );

                lines_inserted = lines_inserted || layout.inserted_newline;

                if (layout.source_code != formatted)
                {
                    formatted = std::move(layout.source_code);

                    if (m_settings.single_line_brace_style() != BraceStyle::Keep)
                    {
                        tree = parse_source(m_parser.get(), formatted);
                    }
                }
            }

            if (m_settings.single_line_brace_style() != BraceStyle::Keep)
            {
                BraceLayout::LayoutResult layout = BraceLayout::ApplySingleLineStyle
                (
                      formatted
                    , ts_tree_root_node(tree.get())
                    , m_settings.single_line_brace_style()
                );

                lines_inserted = lines_inserted || layout.inserted_newline;
                formatted = std::move(layout.source_code);
            }

            if (formatted == before)
            {
                break;
            }
        }
    }

    // Spacing normalization does not change the line structure, so it runs
    // after the brace passes and before the final parse for indentation.
    const bool has_spacing_passes = m_settings.around_operators().has_value()
                                 || m_settings.after_comma().has_value()
                                 || m_settings.before_keyword_parens().has_value()
                                 || m_settings.inside_parentheses().has_value()
                                 || m_settings.inside_empty_parentheses().has_value()
                                 || m_settings.inside_braces().has_value()
                                 || m_settings.inside_empty_braces().has_value()
                                 || m_settings.inside_angle_brackets().has_value()
                                 || m_settings.inside_empty_angle_brackets().has_value()
                                 || m_settings.before_angle_brackets().has_value()
                                 || m_settings.type_modifiers().has_value()
                                 ;

    if (has_spacing_passes)
    {
        const TS::TreePtr spacing_tree = parse_source(m_parser.get(), formatted);
        formatted = Spacing::Apply(formatted, ts_tree_root_node(spacing_tree.get()), m_settings);
    }

    // Normalize and Keep with inserted newlines take the indent style from the text:
    // the most common character and size by the most common growth step (otherwise
    // the GCD of widths). If there are no pure indents, spaces with the configured
    // size are used. Keep without insertions preserves indents as is.
    Settings effective_settings = m_settings;

    const bool detect_indent = m_settings.indent_style() == IndentStyle::Normalize
                            || (m_settings.indent_style() == IndentStyle::Keep && lines_inserted);

    // The same Normalize mechanism determines the indent character and size for lines
    // inserted by the brace passes: they have no original indent, and under Keep
    // they would otherwise stay at column zero.
    std::optional<IndentDetection::DetectedIndent> detected_indent;
    if (detect_indent || lines_inserted)
    {
        detected_indent = IndentDetection::Detect(source_code);
    }

    if (detect_indent)
    {
        effective_settings = with_indent
        (
              m_settings
            , detected_indent ? detected_indent->style : IndentStyle::Spaces
            , detected_indent ? detected_indent->size : m_settings.indent_size()
        );
    }

    const Settings inserted_settings = detected_indent
        ? with_indent(m_settings, detected_indent->style, detected_indent->size)
        : effective_settings;

    const std::vector<std::size_t> inserted_line_starts = lines_inserted
        ? detect_inserted_line_starts(source_code, formatted)
        : std::vector<std::size_t>{};

    const TS::TreePtr tree = parse_source(m_parser.get(), formatted);

    // Line endings are counted on the original text, before the brace passes:
    // lines inserted by them must not affect the "most common" style.
    const LineEndings::DetectedEndings detected_endings = LineEndings::Detect(source_code);

    return format_cpp(ts_tree_root_node(tree.get()), formatted, effective_settings, detected_endings, inserted_line_starts, inserted_settings);
}
catch(...)
{
    std::throw_with_nested(std::runtime_error("Format error"));
}

const Settings& Formatter::settings() const noexcept
{
    return m_settings;
}

Formatter::Formatter(Settings settings)
    : m_settings(std::move(settings))
{
    m_parser = TS::ParserPtr(ts_parser_new());
    if (nullptr == m_parser)
    {
        throw std::runtime_error("Parser creation error");
    }

    TSLanguage* lang = tree_sitter_cpp();
    if (nullptr == lang)
    {
      throw std::runtime_error("Language loading error");
    }

    if (!ts_parser_set_language(m_parser.get(), lang))
    {
        throw std::runtime_error("Language loading error: incompatible tree-sitter ABI");
    }
}

