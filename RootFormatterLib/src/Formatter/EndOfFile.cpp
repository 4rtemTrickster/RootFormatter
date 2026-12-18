#include "EndOfFile.h"

namespace
{

bool is_line_break(const char ch)
{
    return ch == '\n' || ch == '\r';
}

}  // namespace

namespace EndOfFile
{

std::string Apply(std::string text, const FinalNewlineStyle style, const std::string_view terminator)
{
    if (style == FinalNewlineStyle::Keep || text.empty())
    {
        return text;
    }

    while (!text.empty() && is_line_break(text.back()))
    {
        text.pop_back();
    }

    if (style == FinalNewlineStyle::Add)
    {
        text.append(terminator);
    }

    return text;
}

}  // namespace EndOfFile
