#include "TextEdits.h"

#include <boost/range/algorithm/stable_sort.hpp>

namespace TextEdits
{

std::string Apply(const std::string& source, std::vector<Edit> edits)
{
    if (edits.empty())
    {
        return source;
    }

    boost::range::stable_sort(edits, [](const Edit& lhs, const Edit& rhs) { return lhs.start < rhs.start; });

    std::size_t inserted_bytes = 0;
    for (const Edit& edit : edits)
    {
        inserted_bytes += edit.text.size();
    }

    std::string result;
    result.reserve(source.size() + inserted_bytes);

    std::size_t cursor = 0;
    for (const Edit& edit : edits)
    {
        // Пересекающиеся и выходящие за границы правки пропускаются: лучше
        // потерять правку, чем молча испортить вывод underflow'ом.
        if (edit.start < cursor || edit.end < edit.start || edit.end > source.size())
        {
            continue;
        }

        result.append(source, cursor, edit.start - cursor);
        result.append(edit.text);
        cursor = edit.end;
    }

    result.append(source, cursor, std::string::npos);

    return result;
}

bool InsertsNewline(const std::vector<Edit>& edits)
{
    for (const Edit& edit : edits)
    {
        if (edit.text.find('\n') != std::string::npos)
        {
            return true;
        }
    }

    return false;
}

}  // namespace TextEdits
