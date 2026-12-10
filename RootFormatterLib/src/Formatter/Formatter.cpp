#include "Formatter.h"

#include <algorithm>
#include <cstdint>
#include <exception>
#include <limits>
#include <stdexcept>
#include <string_view>
#include <utility>
#include <vector>

#include "tree_sitter/api.h"

#include "TS/Types.h"

extern "C" TSLanguage* tree_sitter_cpp();

namespace
{

struct ByteSpan
{
    uint32_t start = 0;
    uint32_t end = 0;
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

        std::sort(m_starts.begin(), m_starts.end());
        std::sort(m_ends.begin(), m_ends.end());
    }

    [[nodiscard]] int count_containing(const uint32_t position) const
    {
        // {start < position} минус {end <= position}: end > start всегда,
        // поэтому второе множество вложено в первое.
        const auto starts_before = std::lower_bound(m_starts.begin(), m_starts.end(), position);
        const auto ends_before_or_at = std::upper_bound(m_ends.begin(), m_ends.end(), position);

        const auto count = std::distance(m_starts.begin(), starts_before)
            - std::distance(m_ends.begin(), ends_before_or_at);

        return static_cast<int>(count);
    }

    [[nodiscard]] bool ends_at(const uint32_t position) const
    {
        return std::binary_search(m_ends.begin(), m_ends.end(), position);
    }

    /// Как count_containing, но учитывает диапазон, начинающийся ровно в position:
    /// тело if/for без скобок начинается с первого токена своей строки.
    [[nodiscard]] int count_covering(const uint32_t position) const
    {
        const auto starts_not_after = std::upper_bound(m_starts.begin(), m_starts.end(), position);
        const auto ends_before_or_at = std::upper_bound(m_ends.begin(), m_ends.end(), position);

        const auto count = std::distance(m_starts.begin(), starts_not_after)
            - std::distance(m_ends.begin(), ends_before_or_at);

        return static_cast<int>(count);
    }

    /// Есть ли среди диапазонов начинающийся строго внутри (begin, end).
    [[nodiscard]] bool contains_start_in(const uint32_t begin, const uint32_t end) const
    {
        const auto it = std::upper_bound(m_starts.begin(), m_starts.end(), begin);
        return it != m_starts.end() && *it < end;
    }

    [[nodiscard]] const std::vector<ByteSpan>& spans() const noexcept { return m_spans; }

private:
    std::vector<ByteSpan> m_spans;
    std::vector<uint32_t> m_starts;
    std::vector<uint32_t> m_ends;
};

bool is_block_node(const std::string_view type)
{
    return type == "compound_statement"
        || type == "field_declaration_list"
        || type == "declaration_list"
        || type == "enumerator_list"
        || type == "case_statement";
}

bool is_continuation_node(const std::string_view type)
{
    return type == "argument_list"
        || type == "parameter_list"
        || type == "parenthesized_expression"
        || type == "condition_clause"
        || type == "initializer_list"
        || type == "conditional_expression";
}

/// Тела if/for/while без фигурных скобок тоже дают один уровень отступа.
void add_statement_body(const TSNode body, SpanSet& statement_spans)
{
    if (ts_node_is_null(body)) { return; }
    if (std::string_view(ts_node_type(body)) == "compound_statement") { return; }

    statement_spans.add({ts_node_start_byte(body), ts_node_end_byte(body)});
}

void collect_statement_body_spans(const TSNode node, SpanSet& statement_spans)
{
    const std::string_view type = ts_node_type(node);

    if (type == "if_statement")
    {
        add_statement_body(
            ts_node_child_by_field_name(node, "consequence", 11), statement_spans);

        const TSNode alternative = ts_node_child_by_field_name(node, "alternative", 11);

        if (!ts_node_is_null(alternative)
            && std::string_view(ts_node_type(alternative)) == "else_clause")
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
    else if (type == "for_statement" || type == "while_statement"
        || type == "do_statement" || type == "range_based_for_statement")
    {
        add_statement_body(ts_node_child_by_field_name(node, "body", 4), statement_spans);
    }
}

void collect_spans(
    const TSNode root,
    SpanSet& block_spans,
    SpanSet& statement_spans,
    SpanSet& continuation_spans)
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

TSNode find_node_at(TSNode node, const uint32_t position)
{
    while (!ts_node_is_null(node))
    {
        TSNode next{};
        uint32_t lo = 0;
        uint32_t hi = ts_node_child_count(node);

        // Дети tree-sitter упорядочены по позиции: бинарный поиск вместо линейного.
        while (lo < hi)
        {
            const uint32_t mid = lo + (hi - lo) / 2;
            const TSNode child = ts_node_child(node, mid);
            const uint32_t child_start = ts_node_start_byte(child);
            const uint32_t child_end = ts_node_end_byte(child);

            if (child_end <= position)
            {
                lo = mid + 1;
            }
            else if (child_start > position)
            {
                hi = mid;
            }
            else
            {
                next = child;
                break;
            }
        }

        if (ts_node_is_null(next)) { return node; }
        node = next;
    }

    return node;
}

bool is_inside_multiline_token(const TSNode leaf, const uint32_t position)
{
    for (TSNode node = leaf; !ts_node_is_null(node); node = ts_node_parent(node))
    {
        const std::string_view type = ts_node_type(node);
        const bool is_atomic = type == "comment"
            || type == "string_literal"
            || type == "raw_string_literal"
            || type == "char_literal";

        if (is_atomic && ts_node_start_byte(node) < position && position < ts_node_end_byte(node))
        {
            return true;
        }
    }

    return false;
}

bool is_inside_preproc_arg(const TSNode leaf)
{
    for (TSNode node = leaf; !ts_node_is_null(node); node = ts_node_parent(node))
    {
        if (std::string_view(ts_node_type(node)) == "preproc_arg")
        {
            return true;
        }
    }

    return false;
}

bool is_access_specifier(const TSNode leaf)
{
    const std::string_view type = ts_node_type(leaf);
    if (type == "access_specifier" || type == "public" || type == "private" || type == "protected")
    {
        return true;
    }

    const TSNode parent = ts_node_parent(leaf);
    return !ts_node_is_null(parent) && std::string_view(ts_node_type(parent)) == "access_specifier";
}

int count_continuation(
    const SpanSet& plain_continuation_spans,
    const SpanSet& block_containing_continuation_spans,
    const SpanSet& block_spans,
    const uint32_t position)
{
    // Обычные continuation-диапазоны не содержат вложенных блоков и не могут быть
    // перекрыты ими: считаем их границы бинарным поиском.
    int count = plain_continuation_spans.count_containing(position);

    // Для диапазонов, внутри которых начинается блок (например, тело лямбды
    // в списке аргументов), нужна точная проверка по позиции.
    for (const ByteSpan& span : block_containing_continuation_spans.spans())
    {
        if (!(span.start < position && position < span.end)) { continue; }

        const bool superseded_by_block = std::any_of(
            block_spans.spans().begin(), block_spans.spans().end(),
            [&span, position](const ByteSpan& block)
            {
                return span.start < block.start && block.start < position && position < block.end;
            });

        if (!superseded_by_block) { ++count; }
    }

    return count;
}

int clamp_to_zero(const int value)
{
    return std::max(0, value);
}

std::string make_indent(const int level, const Settings& settings)
{
    if (level <= 0) { return {}; }

    const std::size_t levels = static_cast<std::size_t>(level);
    if (settings.indent_style() == IndentStyle::Tabs)
    {
        return std::string(levels, '\t');
    }

    return std::string(levels * settings.indent_width(), ' ');
}

std::string format_line(
    const std::string_view line,
    const std::size_t line_offset,
    const TSNode root,
    const SpanSet& block_spans,
    const SpanSet& statement_spans,
    const SpanSet& plain_continuation_spans,
    const SpanSet& block_containing_continuation_spans,
    const Settings& settings)
{
    const std::size_t first = line.find_first_not_of(" \t\r");
    if (std::string_view::npos == first)
    {
        return "\n";
    }

    std::string_view content = line.substr(first);
    while (!content.empty() && (content.back() == ' ' || content.back() == '\t' || content.back() == '\r'))
    {
        content.remove_suffix(1);
    }

    if (content.empty())
    {
        return "\n";
    }

    const uint32_t position = static_cast<uint32_t>(line_offset + first);
    const TSNode leaf = find_node_at(root, position);

    if (is_inside_multiline_token(leaf, position))
    {
        std::string_view preserved = line;
        if (!preserved.empty() && preserved.back() == '\r') { preserved.remove_suffix(1); }

        return std::string(preserved) + '\n';
    }

    // Preprocessor directives always start at column zero.
    if (content.front() == '#')
    {
        return std::string(content) + '\n';
    }

    // Continuation lines of a macro body keep their original whitespace.
    if (is_inside_preproc_arg(leaf))
    {
        std::string_view preserved = line;
        if (!preserved.empty() && preserved.back() == '\r') { preserved.remove_suffix(1); }

        return std::string(preserved) + '\n';
    }

    int depth = block_spans.count_containing(position)
        + statement_spans.count_covering(position);

    int continuation = count_continuation(
        plain_continuation_spans, block_containing_continuation_spans, block_spans, position);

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
    const bool only_closing_braces = std::all_of(
        content.begin(), content.end(), [](const char ch) { return ch == '}'; });

    if (only_closing_braces)
    {
        std::string result;
        int level = depth + continuation;

        for (std::size_t i = 0; i < content.size(); ++i)
        {
            if (block_spans.ends_at(position + static_cast<uint32_t>(i) + 1))
            {
                --level;
            }

            result += make_indent(clamp_to_zero(level), settings) + "}\n";
        }

        return result;
    }

    if (first_char == '}' && block_spans.ends_at(position + 1))
    {
        --depth;
    }

    const int indent = clamp_to_zero(depth) + continuation;

    return make_indent(indent, settings) + std::string(content) + '\n';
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
        if (std::string::npos == line_end) { line_end = source_code.size(); }

        const std::string_view line(source_code.data() + line_start, line_end - line_start);
        result += format_line(
            line, line_start, root, block_spans, statement_spans,
            plain_continuation_spans, block_containing_continuation_spans, settings);

        if (line_end == source_code.size()) { break; }

        line_start = line_end + 1;
    }

    return result;
}

}  // namespace

std::string Formatter::format(const std::string& source_code)
{
    try
    {
        if (std::string::npos == source_code.find_first_not_of(" \t\r\n"))
        {
            return "";
        }

        if (source_code.size() > static_cast<std::size_t>(std::numeric_limits<uint32_t>::max()))
        {
            throw std::runtime_error("Source file is too large");
        }

        TS::TreePtr tree = TS::TreePtr(ts_parser_parse_string
        (
              m_parser.get()
            , nullptr // old_tree
            , source_code.c_str()
            , static_cast<uint32_t>(source_code.length())
        ));

        if (nullptr == tree)
        {
            throw std::runtime_error("Source code parsing error");
        }

        const TSNode root = ts_tree_root_node(tree.get());

        return format_cpp(root, source_code, m_settings);
    }
    catch(...)
    {
        std::throw_with_nested(std::runtime_error("Format error"));
    }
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
