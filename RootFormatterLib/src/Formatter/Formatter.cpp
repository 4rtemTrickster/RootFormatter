#include "Formatter.h"

#include <algorithm>
#include <boost/algorithm/cxx11/all_of.hpp>
#include <boost/range/algorithm/binary_search.hpp>
#include <boost/range/algorithm/lower_bound.hpp>
#include <boost/range/algorithm/sort.hpp>
#include <boost/range/algorithm/upper_bound.hpp>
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
#include "IndentDetection.h"
#include "TS/NodeUtils.h"
#include "TS/Types.h"

extern "C" TSLanguage* tree_sitter_cpp();

namespace
{

// Типы узлов tree-sitter.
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
constexpr const char* CONDITIONAL_EXPRESSION   = "conditional_expression";

constexpr const char* IF_STATEMENT              = "if_statement";
constexpr const char* FOR_STATEMENT             = "for_statement";
constexpr const char* WHILE_STATEMENT           = "while_statement";
constexpr const char* DO_STATEMENT              = "do_statement";
constexpr const char* RANGE_BASED_FOR_STATEMENT = "range_based_for_statement";
constexpr const char* ELSE_CLAUSE               = "else_clause";

constexpr const char* COMMENT            = "comment";
constexpr const char* STRING_LITERAL     = "string_literal";
constexpr const char* RAW_STRING_LITERAL = "raw_string_literal";
constexpr const char* CHAR_LITERAL       = "char_literal";

constexpr const char* ACCESS_SPECIFIER = "access_specifier";
constexpr const char* PUBLIC           = "public";
constexpr const char* PRIVATE          = "private";
constexpr const char* PROTECTED        = "protected";

// Имена полей tree-sitter.
constexpr const char* CONSEQUENCE_FIELD = "consequence";
constexpr const char* ALTERNATIVE_FIELD = "alternative";
constexpr const char* BODY_FIELD        = "body";

constexpr const char* LINE_LEADING_WHITESPACE = " \t\r";
constexpr const char* ALL_WHITESPACE          = " \t\r\n";
constexpr const char* NEW_LINE                = "\n";
constexpr const char* CLOSING_BRACE_LINE      = "}\n";

struct ByteSpan
{
    uint32_t start = 0;
    uint32_t end   = 0;
};

/// Набор байтовых диапазонов с отсортированными границами:
/// подсчёт вложенности и проверка закрытия диапазона за O(log n).
class SpanSet final
{
public:
    void add(const ByteSpan span) { m_spans.push_back(span); }

    void finalize()
    {
        m_starts.reserve(m_spans.size());
        m_ends.reserve(m_spans.size());

        for (const ByteSpan& span : m_spans)
        {
            m_starts.push_back(span.start);
            m_ends.push_back(span.end);
        }

        boost::range::sort(m_starts);
        boost::range::sort(m_ends);
    }

    [[nodiscard]]
    int count_containing(const uint32_t position) const
    {
        // {start < position} минус {end <= position}: end > start всегда,
        // поэтому второе множество вложено в первое.
        const auto starts_before     = boost::range::lower_bound(m_starts, position);
        const auto ends_before_or_at = boost::range::upper_bound(m_ends, position);

        const auto count = std::distance(m_starts.begin(), starts_before) - std::distance(m_ends.begin(), ends_before_or_at);

        return static_cast<int>(count);
    }

    [[nodiscard]]
    bool ends_at(const uint32_t position) const
    {
        return boost::range::binary_search(m_ends, position);
    }

    /// Как count_containing, но учитывает диапазон, начинающийся ровно в position:
    /// тело if/for без скобок начинается с первого токена своей строки.
    [[nodiscard]]
    int count_covering(const uint32_t position) const
    {
        const auto starts_not_after  = boost::range::upper_bound(m_starts, position);
        const auto ends_before_or_at = boost::range::upper_bound(m_ends, position);

        const auto count = std::distance(m_starts.begin(), starts_not_after) - std::distance(m_ends.begin(), ends_before_or_at);

        return static_cast<int>(count);
    }

    /// Есть ли среди диапазонов начинающийся строго внутри (begin, end).
    [[nodiscard]]
    bool contains_start_in(const uint32_t begin, const uint32_t end) const
    {
        const auto it = boost::range::upper_bound(m_starts, begin);
        return it != m_starts.end() && *it < end;
    }

    [[nodiscard]]
    const std::vector<ByteSpan>& spans() const noexcept { return m_spans; }

private:

    std::vector<ByteSpan> m_spans;
    std::vector<uint32_t> m_starts;
    std::vector<uint32_t> m_ends;
};

TS::TreePtr parse_source(TSParser* const parser, const std::string& source_code)
{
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

bool is_block_node(const std::string_view type)
{
    return type == COMPOUND_STATEMENT
        || type == FIELD_DECLARATION_LIST
        || type == DECLARATION_LIST
        || type == ENUMERATOR_LIST
        || type == CASE_STATEMENT
        ;
}

bool is_continuation_node(const std::string_view type)
{
    return type == ARGUMENT_LIST
        || type == PARAMETER_LIST
        || type == PARENTHESIZED_EXPRESSION
        || type == CONDITION_CLAUSE
        || type == INITIALIZER_LIST
        || type == CONDITIONAL_EXPRESSION
        ;
}

/// Тела if/for/while без фигурных скобок тоже дают один уровень отступа.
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
                add_statement_body(ts_node_named_child(alternative, i), statement_spans);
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
          || type == RANGE_BASED_FOR_STATEMENT
    )
    {
        add_statement_body(child_by_field_name(node, BODY_FIELD), statement_spans);
    }
}

void collect_spans
(
      const TSNode root
    , SpanSet&     block_spans
    , SpanSet&     statement_spans
    , SpanSet&     continuation_spans
)
{
    // Явный стек вместо рекурсии: глубоко вложенный вход не должен ронять процесс
    // переполнением стека.
    std::vector<TSNode> pending{root};

    while (!pending.empty())
    {
        const TSNode node = pending.back();
        pending.pop_back();

        if (ts_node_is_null(node)) { continue; }

        const std::string_view type = ts_node_type(node);
        const ByteSpan span{ts_node_start_byte(node), ts_node_end_byte(node)};

        if (is_block_node(type))
        {
            block_spans.add(span);
        }
        else if (is_continuation_node(type))
        {
            continuation_spans.add(span);
        }

        collect_statement_body_spans(node, statement_spans);

        const uint32_t child_count = ts_node_child_count(node);
        for (uint32_t i = 0; i < child_count; ++i)
        {
            pending.push_back(ts_node_child(node, i));
        }
    }
}

bool is_inside_multiline_token(const TSNode leaf, const uint32_t position)
{
    for (TSNode node = leaf; !ts_node_is_null(node); node = ts_node_parent(node))
    {
        const std::string_view type = ts_node_type(node);
        const bool is_atomic = type == COMMENT
                            || type == STRING_LITERAL
                            || type == RAW_STRING_LITERAL
                            || type == CHAR_LITERAL
                            ;

        if (is_atomic && ts_node_start_byte(node) < position && position < ts_node_end_byte(node))
        {
            return true;
        }
    }

    return false;
}

bool is_access_specifier(const TSNode leaf)
{
    const std::string_view type = ts_node_type(leaf);
    if (type == ACCESS_SPECIFIER || type == PUBLIC || type == PRIVATE || type == PROTECTED)
    {
        return true;
    }

    const TSNode parent = ts_node_parent(leaf);
    return !ts_node_is_null(parent) && std::string_view(ts_node_type(parent)) == ACCESS_SPECIFIER;
}

int count_continuation
(
      const SpanSet& plain_continuation_spans
    , const SpanSet& block_containing_continuation_spans
    , const SpanSet& block_spans
    , const uint32_t position
)
{
    // Обычные continuation-диапазоны не содержат вложенных блоков и не могут быть
    // перекрыты ими: считаем их границы бинарным поиском.
    int count = plain_continuation_spans.count_containing(position);

    // Для диапазонов, внутри которых начинается блок (например, тело лямбды
    // в списке аргументов), нужна точная проверка по позиции.
    for (const ByteSpan& span : block_containing_continuation_spans.spans())
    {
        if (!(span.start < position && position < span.end))
        {
            continue;
        }

        const bool superseded_by_block = std::any_of(block_spans.spans().begin(), block_spans.spans().end(),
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

std::size_t count_newlines(const std::string& text)
{
    return static_cast<std::size_t>(std::count(text.begin(), text.end(), '\n'));
}

/// Текст отступа для заданного числа уровней вложенности.
/// indent_size задаёт число символов на уровень для обоих стилей:
/// 2 при spaces — два пробела, 2 при tabs — две табуляции.
std::string make_indent(const int levels, const Settings& settings)
{
    if (levels <= 0) { return {}; }

    const std::size_t indent_length = static_cast<std::size_t>(levels) * settings.indent_size();
    const char fill = settings.indent_style() == IndentStyle::Tabs ? '\t' : ' ';

    return std::string(indent_length, fill);
}

/// Строка сохраняется как есть (без завершающего CR), с добавленным LF.
std::string preserve_line(const std::string_view line)
{
    std::string_view preserved = line;
    if (!preserved.empty() && preserved.back() == '\r')
    {
        preserved.remove_suffix(1);
    }

    return std::string(preserved) + '\n';
}

std::string format_line
(
      const std::string_view line
    , const std::size_t line_offset
    , const TSNode root
    , const SpanSet& block_spans
    , const SpanSet& statement_spans
    , const SpanSet& plain_continuation_spans
    , const SpanSet& block_containing_continuation_spans
    , const Settings& settings
)
{
    const std::size_t first = line.find_first_not_of(LINE_LEADING_WHITESPACE);
    if (std::string_view::npos == first)
    {
        return NEW_LINE;
    }

    std::string_view content = line.substr(first);
    while (!content.empty() && (content.back() == ' ' || content.back() == '\t' || content.back() == '\r'))
    {
        content.remove_suffix(1);
    }

    if (content.empty())
    {
        return NEW_LINE;
    }

    const uint32_t position = static_cast<uint32_t>(line_offset + first);
    const TSNode leaf = TS::find_node_at(root, position);

    if (is_inside_multiline_token(leaf, position))
    {
        return preserve_line(line);
    }

    // Keep: отступы не пересчитываются, сохраняется исходный ведущий whitespace.
    // Продолжения макросов по-прежнему сохраняются целиком, хвостовые пробелы
    // обычных строк убираются.
    if (settings.indent_style() == IndentStyle::Keep)
    {
        if (TS::is_inside_preproc_arg(leaf))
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

    // Preprocessor directives always start at column zero.
    if (content.front() == '#')
    {
        return std::string(content) + '\n';
    }

    // Continuation lines of a macro body keep their original whitespace.
    if (TS::is_inside_preproc_arg(leaf))
    {
        return preserve_line(line);
    }

    int depth = block_spans.count_containing(position) + statement_spans.count_covering(position);

    int continuation = count_continuation(plain_continuation_spans, block_containing_continuation_spans, block_spans, position);

    const char first_char = content.front();
    if (first_char == ')' || first_char == ']' || first_char == '}')
    {
        continuation = clamp_to_zero(continuation - 1);
    }

    if (is_access_specifier(leaf))
    {
        --depth;
    }

    // Строка только из закрывающих фигурных скобок: каждую печатаем на её уровне.
    const bool only_closing_braces = boost::algorithm::all_of(content, [](const char ch) { return ch == '}'; });

    if (only_closing_braces)
    {
        std::string result;
        int brace_level = depth + continuation;

        for (std::size_t i = 0; i < content.size(); ++i)
        {
            if (block_spans.ends_at(position + static_cast<uint32_t>(i) + 1))
            {
                --brace_level;
            }

            result += make_indent(clamp_to_zero(brace_level), settings) + CLOSING_BRACE_LINE;
        }

        return result;
    }

    if (first_char == '}' && block_spans.ends_at(position + 1))
    {
        --depth;
    }

    const int indent_levels = clamp_to_zero(depth) + continuation;

    return make_indent(indent_levels, settings) + std::string(content) + '\n';
}

std::string format_cpp(const TSNode root, const std::string& source_code, const Settings& settings)
{
    SpanSet block_spans;
    SpanSet statement_spans;
    SpanSet continuation_spans;
    collect_spans(root, block_spans, statement_spans, continuation_spans);
    block_spans.finalize();
    statement_spans.finalize();

    // Continuation-диапазоны без вложенных блоков можно считать бинарным поиском;
    // остальные (лямбда внутри списка аргументов) требуют проверки по позиции.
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

    std::size_t line_start = 0;
    while (line_start < source_code.size())
    {
        std::size_t line_end = source_code.find('\n', line_start);
        if (std::string::npos == line_end)
        {
            line_end = source_code.size();
        }

        const std::string_view line(source_code.data() + line_start, line_end - line_start);
        result += format_line
        (
              line
            , line_start
            , root
            , block_spans
            , statement_spans
            , plain_continuation_spans
            , block_containing_continuation_spans
            , settings
        );

        if (line_end == source_code.size())
        {
            break;
        }

        line_start = line_end + 1;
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

    const bool has_brace_passes = m_settings.brace_style()             != BraceStyle::Leave
                               || m_settings.single_line_brace_style() != BraceStyle::Leave
                               ;

    bool lines_inserted = false;

    if (has_brace_passes)
    {
        // Проходы влияют друг на друга (single_line создаёт многострочные блоки),
        // поэтому повторяем их до неподвижной точки.
        constexpr int MAX_BRACE_PASSES = 5;

        for (int pass = 0; pass < MAX_BRACE_PASSES; ++pass)
        {
            const std::string before = formatted;
            const std::size_t newlines_before = count_newlines(before);

            TS::TreePtr tree = parse_source(m_parser.get(), formatted);

            if (m_settings.brace_style() != BraceStyle::Leave)
            {
                std::string next = BraceLayout::ApplyMultilineStyle
                (
                      formatted
                    , ts_tree_root_node(tree.get())
                    , m_settings.brace_style()
                );

                if (next != formatted)
                {
                    formatted = std::move(next);

                    if (m_settings.single_line_brace_style() != BraceStyle::Leave)
                    {
                        tree = parse_source(m_parser.get(), formatted);
                    }
                }
            }

            if (m_settings.single_line_brace_style() != BraceStyle::Leave)
            {
                formatted = BraceLayout::ApplySingleLineStyle
                (
                      formatted
                    , ts_tree_root_node(tree.get())
                    , m_settings.single_line_brace_style()
                );
            }

            if (count_newlines(formatted) > newlines_before)
            {
                lines_inserted = true;
            }

            if (formatted == before)
            {
                break;
            }
        }
    }

    // Normalize и Keep с вставленными переносами берут вид отступа из текста:
    // наиболее частый символ и размер по наиболее частому шагу роста (иначе
    // НОД ширин). Если чистых отступов нет, используются пробелы с заданным
    // size. Keep без переносов сохраняет отступы как есть.
    Settings effective_settings = m_settings;

    const bool detect_indent = m_settings.indent_style() == IndentStyle::Normalize
                            || (m_settings.indent_style() == IndentStyle::Keep && lines_inserted);

    if (detect_indent)
    {
        const std::optional<IndentDetection::DetectedIndent> detected = IndentDetection::Detect(source_code);

        effective_settings = Settings
        (
              detected ? detected->style : IndentStyle::Spaces
            , detected ? detected->size : m_settings.indent_size()
            , m_settings.brace_style()
            , m_settings.single_line_brace_style()
        );
    }

    const TS::TreePtr tree = parse_source(m_parser.get(), formatted);

    return format_cpp(ts_tree_root_node(tree.get()), formatted, effective_settings);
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

    ts_parser_set_language(m_parser.get(), lang);
}

