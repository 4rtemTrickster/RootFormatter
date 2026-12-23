#include "BraceText.h"

#include <cstddef>
#include <string>
#include <string_view>

#include "TS/TokenText.h"

namespace BraceDetail
{

bool is_horizontal_space(const char ch)
{
    return ch == ' ' || ch == '\t' || ch == '\r';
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

bool is_at_line_start(const std::string& source, const std::size_t position)
{
    return is_space_between(source, line_start_of(source, position), position);
}

bool is_at_line_end(const std::string& source, const std::size_t position)
{
    const std::size_t line_end = line_end_of(source, position);

    // The brace is at the newline position: nothing follows it.
    if (line_end <= position)
    {
        return true;
    }

    const std::string_view tail = trim_horizontal(std::string_view(source.data() + position + 1, line_end - position - 1));

    if (tail.empty())
    {
        return true;
    }

    if (tail.starts_with(TS::LINE_COMMENT))
    {
        return true;
    }

    if (!tail.starts_with(TS::BLOCK_COMMENT_START))
    {
        return false;
    }

    // After the block comment closes only spaces are allowed:
    // otherwise code remains on the brace line.
    const std::size_t comment_end = tail.find(TS::BLOCK_COMMENT_END, TS::BLOCK_COMMENT_START.size());
    if (comment_end == std::string_view::npos)
    {
        return false;
    }

    return trim_horizontal(tail.substr(comment_end + TS::BLOCK_COMMENT_END.size())).empty();
}

}  // namespace BraceDetail
