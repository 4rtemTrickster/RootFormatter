#include "BracePairs.h"

#include <cctype>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "tree_sitter/api.h"

#include "BraceText.h"
#include "Formatter/TextEdits.h"
#include "TS/NodeUtils.h"
#include "TS/SpanSet.h"

namespace BraceDetail
{

namespace
{

// tree-sitter node types whose braces are part of the node.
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

bool is_block_node(const std::string_view type)
{
    return type == COMPOUND_STATEMENT
        || type == FIELD_DECLARATION_LIST
        || type == DECLARATION_LIST
        || type == ENUMERATOR_LIST;
}

// The while belongs to do-while, not to a plain while loop.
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

bool is_identifier_char(const char ch)
{
    const unsigned char value = static_cast<unsigned char>(ch);
    return std::isalnum(value) != 0 || value == '_';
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

}  // namespace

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

void add_chain_join_edit
(
      const std::string& source
    , const TSNode root
    , const TS::SpanSet& preproc_arg_spans
    , const std::size_t close
    , std::vector<TextEdits::Edit>& edits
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

}  // namespace BraceDetail
