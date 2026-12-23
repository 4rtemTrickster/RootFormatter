#include "IndentDetection.h"

#include <algorithm>
#include <boost/algorithm/cxx11/all_of.hpp>
#include <boost/algorithm/cxx11/any_of.hpp>
#include <boost/range/algorithm/sort.hpp>
#include <cstddef>
#include <cstdint>
#include <numeric>
#include <optional>
#include <string_view>
#include <vector>

namespace
{

bool has_content(const std::string_view text)
{
    return boost::algorithm::any_of(text, [](const char ch) { return ch != ' ' && ch != '\t'; });
}

bool is_pure(const std::string_view text, const char expected)
{
    return boost::algorithm::all_of(text, [expected](const char ch) { return ch == expected; });
}

// Indent size from widths of single-character indents.
// Widths are sorted: the result does not depend on line order in the file.
// The main signal is the most common indent growth step between adjacent
// widths: aligned continuations and other non-structural indents produce
// isolated steps instead of systematic ones. If there is no step (all equal),
// the GCD of widths is used. The result is capped at indent.size.
std::size_t detect_size(std::vector<std::size_t> widths)
{
    if (widths.empty())
    {
        return Settings::DEFAULT_INDENT_SIZE;
    }

    boost::range::sort(widths);

    std::vector<std::size_t> step_counts(Settings::MAX_INDENT_SIZE + 1, 0);

    std::size_t previous = 0;
    for (const std::size_t width : widths)
    {
        if (width <= previous)
        {
            continue;
        }

        const std::size_t step = width - previous;
        if (step <= Settings::MAX_INDENT_SIZE)
        {
            ++step_counts[step];
        }

        previous = width;
    }

    std::size_t best_step  = 0;
    std::size_t best_count = 0;
    for (std::size_t step = 1; step <= Settings::MAX_INDENT_SIZE; ++step)
    {
        if (step_counts[step] > best_count)
        {
            best_step  = step;
            best_count = step_counts[step];
        }
    }

    if (0 == best_step)
    {
        best_step = widths.front();
        for (const std::size_t width : widths)
        {
            best_step = std::gcd(best_step, width);
        }
    }

    return std::min(best_step, Settings::MAX_INDENT_SIZE);
}

}  // namespace

namespace IndentDetection
{

std::optional<DetectedIndent> Detect(const std::string_view source_code, const TS::SpanSet& atomic_token_spans)
{
    std::vector<std::size_t> space_widths;
    std::vector<std::size_t> tab_widths;

    std::size_t line_start = 0;
    while (line_start < source_code.size())
    {
        std::size_t line_end = source_code.find('\n', line_start);
        if (std::string_view::npos == line_end)
        {
            line_end = source_code.size();
        }

        std::string_view line = source_code.substr(line_start, line_end - line_start);

        // CRLF: '\r' is not part of the indent and does not make the line non-empty.
        if (!line.empty() && line.back() == '\r')
        {
            line.remove_suffix(1);
        }

        std::size_t indent_length = 0;
        while (indent_length < line.size() && (line[indent_length] == ' ' || line[indent_length] == '\t'))
        {
            ++indent_length;
        }

        if (indent_length > 0 && has_content(line.substr(indent_length)))
        {
            const std::string_view indent = line.substr(0, indent_length);

            // Line start inside a multiline token: indentation is token content.
            const bool inside_token = atomic_token_spans.count_containing(
                static_cast<uint32_t>(line_start + indent_length)) > 0;

            // Block comment continuations (" * ...", " */") do not reflect
            // the code structure and often have minimal indent.
            if (!inside_token && line[indent_length] != '*')
            {
                if (is_pure(indent, ' '))
                {
                    space_widths.push_back(indent_length);
                }
                else if (is_pure(indent, '\t'))
                {
                    tab_widths.push_back(indent_length);
                }
            }
        }

        line_start = line_end + 1;
    }

    // Tie in votes or no pure indents at all: the style is undetermined.
    if (space_widths.size() == tab_widths.size())
    {
        return std::nullopt;
    }

    const bool tabs = tab_widths.size() > space_widths.size();
    const std::vector<std::size_t>& widths = tabs ? tab_widths : space_widths;

    return DetectedIndent
    {
          tabs ? IndentStyle::Tabs : IndentStyle::Spaces
        , detect_size(widths)
    };
}

}  // namespace IndentDetection



