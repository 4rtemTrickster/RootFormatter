#include "Formatter.h"

#include <cstddef>
#include <cstdint>
#include <exception>
#include <limits>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "tree_sitter/api.h"

#include "Braces/BraceLayout.h"
#include "BlankLines/BlankLines.h"
#include "EndOfFile.h"
#include "Indent/IndentSpans.h"
#include "Indent/InsertedLines.h"
#include "Indent/LineIndent.h"
#include "IndentDetection.h"
#include "LineEndings.h"
#include "Spacing/Spacing.h"
#include "TS/SpanSet.h"
#include "TS/Types.h"

extern "C" TSLanguage* tree_sitter_cpp();

namespace
{

using TS::ByteSpan;
using TS::SpanSet;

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
    IndentDetail::collect_spans(root, block_spans, statement_spans, continuation_spans, atomic_token_spans, preproc_arg_spans, namespace_spans, access_specifier_spans);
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

    IndentDetail::KeepBaseline keep_baseline;

    // Terminator of the last formatted line and whether the source ends
    // inside an atomic token: the final newline pass needs both.
    std::string_view eof_terminator = "\n";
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

        // No-op default: the source's last line has no terminator and no
        // active pass may add one - the original bytes are emitted as is.
        // This also covers a tail inside an atomic token: raw bytes are the
        // only representation that does not change the token content.
        // The raw tail bypasses line-ending conversion by design: the tail
        // has no line break to convert, and a lone trailing CR is trailing
        // whitespace, which belongs to Keep.
        const bool keep_byte_tail = line_end == source_code.size()
                                  && !source_code.empty()
                                  && source_code.back() != '\n'
                                  && settings.final_newline() == FinalNewlineStyle::Keep
                                  && settings.indent_style() == IndentStyle::Keep;

        if (keep_byte_tail)
        {
            result.append(line.data(), line.size());
            unterminated_token_tail = true;
            break;
        }

        std::string_view terminator = LineEndings::Terminator(line, detected_endings, settings.line_ending());

        // A newline inside an atomic token (raw string, multiline
        // comment) belongs to its content: preserve the original
        // ending so the literal value does not change.
        const auto newline_position = static_cast<uint32_t>(line_start + line.size());
        if (atomic_token_spans.count_containing(newline_position) > 0)
        {
            terminator = LineEndings::OwnTerminator(line);
        }

        std::string formatted_line = IndentDetail::format_line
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
        // Raw string and comment content is excluded from the vote: embedded
        // code samples would otherwise skew the detected size.
        const TS::TreePtr detection_tree = parse_source(m_parser.get(), source_code);
        TS::SpanSet atomic_token_spans;
        IndentDetail::collect_atomic_token_spans(ts_tree_root_node(detection_tree.get()), atomic_token_spans);
        atomic_token_spans.finalize();
        detected_indent = IndentDetection::Detect(source_code, atomic_token_spans);
    }

    if (detect_indent)
    {
        effective_settings = m_settings.with_indent
        (
              detected_indent ? detected_indent->style : IndentStyle::Spaces
            , detected_indent ? detected_indent->size : m_settings.indent_size()
        );
    }

    const Settings inserted_settings = detected_indent
        ? m_settings.with_indent(detected_indent->style, detected_indent->size)
        : effective_settings;

    // Blank lines are formatted after the passes that change the line structure.
    // The pass removes or inserts only empty lines, so the tree is rebuilt
    // only when it edits something. With no blank line rule set, the pass is
    // skipped entirely: the layout is the author's.
    TS::TreePtr tree = parse_source(m_parser.get(), formatted);

    if (m_settings.blank_lines().has_value())
    {
        std::string with_blank_lines = BlankLines::Apply(formatted, ts_tree_root_node(tree.get()), m_settings);

        if (with_blank_lines != formatted)
        {
            formatted = std::move(with_blank_lines);
            tree = parse_source(m_parser.get(), formatted);
        }
    }

    // Line starts are taken after the blank line pass: it shifts the lines below it.
    const std::vector<std::size_t> inserted_line_starts = lines_inserted
        ? IndentDetail::detect_inserted_line_starts(source_code, formatted)
        : std::vector<std::size_t>{};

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
