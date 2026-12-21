#include "InsertedLines.h"

#include <cstddef>
#include <string>
#include <vector>

namespace IndentDetail
{

namespace
{

bool is_any_space(const char ch)
{
    return ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n';
}

}  // namespace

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

}  // namespace IndentDetail
