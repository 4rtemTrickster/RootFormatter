#include "BraceLayout.h"

#include <algorithm>
#include <boost/range/algorithm/stable_sort.hpp>
#include <cctype>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "tree_sitter/api.h"

#include "TS/NodeUtils.h"
#include "TS/SpanSet.h"

namespace
{

// Типы узлов tree-sitter, у которых фигурные скобки являются частью узла.
constexpr const char* COMPOUND_STATEMENT     = "compound_statement";
constexpr const char* FIELD_DECLARATION_LIST = "field_declaration_list";
constexpr const char* DECLARATION_LIST       = "declaration_list";
constexpr const char* ENUMERATOR_LIST        = "enumerator_list";

constexpr const char* DO_STATEMENT    = "do_statement";
constexpr const char* WHILE_STATEMENT = "while_statement";
constexpr const char* COMMENT        = "comment";
constexpr const char* PREPROC_ARG   = "preproc_arg";

constexpr const char* OPEN_BRACE  = "{";
constexpr const char* CLOSE_BRACE = "}";

constexpr const char* ELSE_KEYWORD  = "else";
constexpr const char* CATCH_KEYWORD = "catch";
constexpr const char* WHILE_KEYWORD = "while";

constexpr std::string_view LINE_COMMENT        = "//";
constexpr std::string_view BLOCK_COMMENT_START = "/*";
constexpr std::string_view BLOCK_COMMENT_END   = "*/";

constexpr std::size_t NOT_FOUND = std::string::npos;

bool is_block_node(const std::string_view type)
{
    return type == COMPOUND_STATEMENT
        || type == FIELD_DECLARATION_LIST
        || type == DECLARATION_LIST
        || type == ENUMERATOR_LIST;
}

bool is_horizontal_space(const char ch)
{
    return ch == ' ' || ch == '\t' || ch == '\r';
}

bool is_identifier_char(const char ch)
{
    const unsigned char value = static_cast<unsigned char>(ch);
    return std::isalnum(value) != 0 || value == '_';
}

std::string_view trim_horizontal(std::string_view text)
{
    while (!text.empty() && is_horizontal_space(text.front()))
    {
        text.remove_prefix(1);
    }

    while (!text.empty() && is_horizontal_space(text.back()))
    {
        text.remove_suffix(1);
    }

    return text;
}

bool is_space_between(const std::string& source, const std::size_t begin, const std::size_t end)
{
    for (std::size_t i = begin; i < end; ++i)
    {
        if (!is_horizontal_space(source[i]))
        {
            return false;
        }
    }

    return true;
}

std::size_t line_start_of(const std::string& source, const std::size_t position)
{
    const std::size_t newline = source.rfind('\n', position);
    return newline == NOT_FOUND ? 0 : newline + 1;
}

std::size_t line_end_of(const std::string& source, const std::size_t position)
{
    const std::size_t newline = source.find('\n', position);
    return newline == NOT_FOUND ? source.size() : newline;
}

/// Позиция скобки — первая непробельная на строке.
bool is_at_line_start(const std::string& source, const std::size_t position)
{
    return is_space_between(source, line_start_of(source, position), position);
}

/// После скобки до конца строки только пробелы или комментарий.
bool is_at_line_end(const std::string& source, const std::size_t position)
{
    const std::size_t line_end = line_end_of(source, position);

    // Скобка на позиции перевода строки: после неё ничего нет.
    if (line_end <= position)
    {
        return true;
    }

    const std::string_view tail = trim_horizontal(std::string_view(source.data() + position + 1, line_end - position - 1));

    if (tail.empty())
    {
        return true;
    }

    if (tail.starts_with(LINE_COMMENT))
    {
        return true;
    }

    if (!tail.starts_with(BLOCK_COMMENT_START))
    {
        return false;
    }

    // После закрытия блочного комментария допустимы только пробелы:
    // иначе на строке со скобкой остаётся код.
    const std::size_t comment_end = tail.find(BLOCK_COMMENT_END, BLOCK_COMMENT_START.size());
    if (comment_end == std::string_view::npos)
    {
        return false;
    }

    return trim_horizontal(tail.substr(comment_end + BLOCK_COMMENT_END.size())).empty();
}

struct PreviousLine
{
    std::size_t start = 0;
    std::size_t content_end = 0;
};

/// Предыдущая непустая строка перед line_start.
std::optional<PreviousLine> previous_line(const std::string& source, const std::size_t line_start)
{
    if (line_start == 0)
    {
        return std::nullopt;
    }

    PreviousLine previous;
    previous.start = line_start >= 2 ? line_start_of(source, line_start - 2) : 0;

    std::size_t content_end = line_start;
    while (content_end > previous.start)
    {
        const char ch = source[content_end - 1];
        if (ch == '\n' || is_horizontal_space(ch))
        {
            --content_end;
            continue;
        }

        break;
    }

    if (content_end == previous.start)
    {
        return std::nullopt;
    }

    previous.content_end = content_end;
    return previous;
}

std::string_view line_content(const std::string& source, const PreviousLine& line)
{
    return std::string_view(source.data() + line.start, line.content_end - line.start);
}

/// Можно ли приклеить открывающую скобку к предыдущей строке.
/// Склейка запрещена, если предыдущая строка продолжается через '\',
/// заканчивается комментарием или находится внутри макроса.
bool can_join_opening
(
      const std::string& source
    , const PreviousLine& previous
    , const TS::SpanSet& comment_spans
    , const TS::SpanSet& preproc_arg_spans
)
{
    const std::string_view content = trim_horizontal(line_content(source, previous));

    if (content.empty() || content.front() == '#')
    {
        return false;
    }

    const char last = content.back();
    if (last == '\\' || last == ';' || last == '{' || last == '}')
    {
        return false;
    }

    const uint32_t last_position = static_cast<uint32_t>(previous.content_end - 1);

    if (comment_spans.count_covering(last_position) > 0)
    {
        return false;
    }

    return preproc_arg_spans.count_covering(last_position) == 0;
}

struct BracePair
{
    std::size_t open  = 0;
    std::size_t close = 0;
};

void collect_brace_pairs(const TSNode root, std::vector<BracePair>& pairs)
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

        if (is_block_node(ts_node_type(node)))
        {
            std::optional<std::size_t> open;
            std::optional<std::size_t> close;

            const uint32_t child_count = ts_node_child_count(node);
            for (uint32_t i = 0; i < child_count; ++i)
            {
                const TSNode child = ts_node_child(node, i);
                const std::string_view type = ts_node_type(child);

                if (!open && type == OPEN_BRACE)
                {
                    open = ts_node_start_byte(child);
                }
                else if (open && type == CLOSE_BRACE)
                {
                    close = ts_node_start_byte(child);
                }
            }

            if (open && close && *close > *open)
            {
                pairs.push_back({*open, *close});
            }
        }

        const uint32_t child_count = ts_node_child_count(node);
        for (uint32_t i = 0; i < child_count; ++i)
        {
            pending.push_back(ts_node_child(node, i));
        }
    }
}

/// Собирает диапазоны комментариев и аргументов препроцессора одним обходом:
/// проверки «внутри ли позиция» затем работают за O(log n) вместо подъёма
/// по родителям (ts_node_parent переспускается от корня на каждый шаг).
void collect_context_spans
(
      const TSNode root
    , TS::SpanSet& comment_spans
    , TS::SpanSet& preproc_arg_spans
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

        if (type == COMMENT)
        {
            comment_spans.add({ts_node_start_byte(node), ts_node_end_byte(node)});
        }
        else if (type == PREPROC_ARG)
        {
            preproc_arg_spans.add({ts_node_start_byte(node), ts_node_end_byte(node)});
        }

        const uint32_t child_count = ts_node_child_count(node);
        for (uint32_t i = 0; i < child_count; ++i)
        {
            pending.push_back(ts_node_child(node, i));
        }
    }

    comment_spans.finalize();
    preproc_arg_spans.finalize();
}

/// while относится к do-while, а не к обычному while-циклу.
bool is_do_while_keyword(const TSNode root, const uint32_t position)
{
    for (TSNode node = TS::find_node_at(root, position); !ts_node_is_null(node); node = ts_node_parent(node))
    {
        const std::string_view type = ts_node_type(node);

        if (type == DO_STATEMENT)
        {
            return true;
        }

        if (type == WHILE_STATEMENT)
        {
            return false;
        }
    }

    return false;
}

bool starts_with_keyword(const std::string& source, const std::size_t position, const std::string_view keyword)
{
    if (position + keyword.size() > source.size())
    {
        return false;
    }

    if (source.compare(position, keyword.size(), keyword.data(), keyword.size()) != 0)
    {
        return false;
    }

    const std::size_t after = position + keyword.size();
    return after == source.size() || !is_identifier_char(source[after]);
}

/// Позиция ключевого слова else/catch/while сразу после close на той же строке.
std::optional<std::size_t> chain_keyword_after(const std::string& source, const std::size_t close)
{
    const std::size_t line_end = line_end_of(source, close);

    std::size_t position = close + 1;
    while (position < line_end && is_horizontal_space(source[position]))
    {
        ++position;
    }

    for (const std::string_view keyword : {std::string_view(ELSE_KEYWORD), std::string_view(CATCH_KEYWORD), std::string_view(WHILE_KEYWORD)})
    {
        if (starts_with_keyword(source, position, keyword))
        {
            return position;
        }
    }

    return std::nullopt;
}

struct Edit
{
    std::size_t start = 0;
    std::size_t end   = 0;
    std::string text;
};

/// Применяет правки за один прямой проход по исходнику.
/// Правки должны быть непересекающимися — коллекторы строят их по
/// неперекрывающимся диапазонам строк.
BraceLayout::LayoutResult apply_edits(const std::string& source, std::vector<Edit> edits)
{
    if (edits.empty())
    {
        return {source, false};
    }

    boost::range::stable_sort(edits, [](const Edit& lhs, const Edit& rhs) { return lhs.start < rhs.start; });

    std::size_t inserted_bytes = 0;
    bool inserted_newline = false;

    for (const Edit& edit : edits)
    {
        inserted_bytes += edit.text.size();
        inserted_newline = inserted_newline || edit.text.find('\n') != NOT_FOUND;
    }

    std::string result;
    result.reserve(source.size() + inserted_bytes);

    std::size_t cursor = 0;
    for (const Edit& edit : edits)
    {
        result.append(source, cursor, edit.start - cursor);
        result.append(edit.text);
        cursor = edit.end;
    }

    result.append(source, cursor, std::string::npos);

    return {std::move(result), inserted_newline};
}

bool is_multiline(const std::string& source, const BracePair& pair)
{
    const std::size_t newline = source.find('\n', pair.open);
    return newline != NOT_FOUND && newline < pair.close;
}

bool has_content_between(const std::string& source, const BracePair& pair)
{
    for (std::size_t i = pair.open + 1; i < pair.close; ++i)
    {
        if (!is_horizontal_space(source[i]))
        {
            return true;
        }
    }

    return false;
}

/// Склеивает close с else/catch/while, стоящим в начале следующей строки.
void add_chain_join_edit
(
      const std::string& source
    , const TSNode root
    , const TS::SpanSet& preproc_arg_spans
    , const std::size_t close
    , std::vector<Edit>& edits
)
{
    std::size_t position = close + 1;
    while (position < source.size() && is_horizontal_space(source[position]))
    {
        ++position;
    }

    if (position >= source.size() || source[position] != '\n')
    {
        return;
    }

    ++position;
    while (position < source.size() && is_horizontal_space(source[position]))
    {
        ++position;
    }

    for (const std::string_view keyword : {std::string_view(ELSE_KEYWORD), std::string_view(CATCH_KEYWORD), std::string_view(WHILE_KEYWORD)})
    {
        if (!starts_with_keyword(source, position, keyword))
        {
            continue;
        }

        const uint32_t keyword_position = static_cast<uint32_t>(position);

        if (keyword == WHILE_KEYWORD && !is_do_while_keyword(root, keyword_position))
        {
            return;
        }

        if (preproc_arg_spans.count_covering(keyword_position) > 0)
        {
            return;
        }

        edits.push_back({close + 1, position, " "});
        return;
    }
}

void collect_multiline_edits
(
      const std::string& source
    , const TSNode root
    , const std::vector<BracePair>& pairs
    , const BraceStyle style
    , const TS::SpanSet& comment_spans
    , const TS::SpanSet& preproc_arg_spans
    , std::vector<Edit>& edits
)
{
    const bool allman = style == BraceStyle::Allman;

    for (const BracePair& pair : pairs)
    {
        if (!is_multiline(source, pair))
        {
            continue;
        }

        // Открывающая скобка: только на границе строки.
        const bool open_at_start = is_at_line_start(source, pair.open);
        const bool open_at_end = is_at_line_end(source, pair.open);

        if (allman)
        {
            if (!open_at_start && open_at_end)
            {
                edits.push_back({pair.open, pair.open, "\n"});
            }
        }
        else if (open_at_start)
        {
            const auto previous = previous_line(source, line_start_of(source, pair.open));
            if (previous && can_join_opening(source, *previous, comment_spans, preproc_arg_spans))
            {
                edits.push_back({previous->content_end, pair.open, " "});
            }
        }

        // Закрывающая скобка: только в начале строки.
        if (!is_at_line_start(source, pair.close))
        {
            continue;
        }

        if (allman)
        {
            if (chain_keyword_after(source, pair.close))
            {
                edits.push_back({pair.close + 1, pair.close + 1, "\n"});
            }
        }
        else
        {
            add_chain_join_edit(source, root, preproc_arg_spans, pair.close, edits);
        }
    }
}

void collect_single_line_edits
(
      const std::string& source
    , const TSNode root
    , const std::vector<BracePair>& pairs
    , const BraceStyle style
    , const TS::SpanSet& preproc_arg_spans
    , std::vector<Edit>& edits
)
{
    for (const BracePair& pair : pairs)
    {
        if (is_multiline(source, pair) || !has_content_between(source, pair))
        {
            continue;
        }

        if (style == BraceStyle::Allman)
        {
            if (!is_at_line_start(source, pair.open))
            {
                edits.push_back({pair.open, pair.open, "\n"});
            }

            if (chain_keyword_after(source, pair.close))
            {
                edits.push_back({pair.close + 1, pair.close + 1, "\n"});
            }
        }
        else
        {
            add_chain_join_edit(source, root, preproc_arg_spans, pair.close, edits);
        }

        edits.push_back({pair.open + 1, pair.open + 1, "\n"});
        edits.push_back({pair.close, pair.close, "\n"});
    }
}

}  // namespace

namespace BraceLayout
{

LayoutResult ApplyMultilineStyle(const std::string& source_code, const TSNode root, const BraceStyle style)
{
    std::vector<BracePair> pairs;
    collect_brace_pairs(root, pairs);

    TS::SpanSet comment_spans;
    TS::SpanSet preproc_arg_spans;
    collect_context_spans(root, comment_spans, preproc_arg_spans);

    std::vector<Edit> edits;
    collect_multiline_edits(source_code, root, pairs, style, comment_spans, preproc_arg_spans, edits);

    return apply_edits(source_code, std::move(edits));
}

LayoutResult ApplySingleLineStyle(const std::string& source_code, const TSNode root, const BraceStyle style)
{
    std::vector<BracePair> pairs;
    collect_brace_pairs(root, pairs);

    TS::SpanSet comment_spans;
    TS::SpanSet preproc_arg_spans;
    collect_context_spans(root, comment_spans, preproc_arg_spans);

    std::vector<Edit> edits;
    collect_single_line_edits(source_code, root, pairs, style, preproc_arg_spans, edits);

    return apply_edits(source_code, std::move(edits));
}

}  // namespace BraceLayout

