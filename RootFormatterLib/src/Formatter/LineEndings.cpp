#include "LineEndings.h"

#include <cstddef>
#include <string>
#include <string_view>

#include "TS/TokenText.h"

namespace LineEndings
{

DetectedEndings Detect(const std::string_view source_code)
{
    DetectedEndings detected;

    std::size_t crlf_count = 0;
    std::size_t lf_count   = 0;

    for (std::size_t i = 0; i < source_code.size(); ++i)
    {
        if (source_code[i] != '\n')
        {
            continue;
        }

        if (i > 0 && source_code[i - 1] == '\r')
        {
            ++crlf_count;
        }
        else
        {
            ++lf_count;
        }
    }

    detected.has_crlf = crlf_count > 0;
    detected.has_lf   = lf_count > 0;
    detected.dominant = crlf_count > lf_count ? LineEnding::Crlf : LineEnding::Lf;

    return detected;
}

std::string_view Terminator
(
      const std::string_view line
    , const DetectedEndings& detected
    , const LineEndingStyle style
)
{
    switch (style)
    {
    case LineEndingStyle::Lf:
        return TS::NEW_LINE;

    case LineEndingStyle::Crlf:
        return TS::CRLF;

    case LineEndingStyle::Normalize:
        return detected.dominant == LineEnding::Crlf ? TS::CRLF : TS::NEW_LINE;

    case LineEndingStyle::Keep:
        // A uniform file keeps its style entirely: lines inserted by
        // the formatter also get its ending.
        if (detected.has_crlf && !detected.has_lf)
        {
            return TS::CRLF;
        }

        if (!detected.has_crlf)
        {
            return TS::NEW_LINE;
        }

        // Mixed file: each line keeps its own ending.
        return OwnTerminator(line);
    }

    return TS::NEW_LINE;
}

std::string_view OwnTerminator(const std::string_view line)
{
    return (!line.empty() && line.back() == '\r') ? TS::CRLF : TS::NEW_LINE;
}

std::string Apply(std::string text, const std::string_view terminator)
{
    if (terminator == TS::NEW_LINE)
    {
        return text;
    }

    std::string result;
    result.reserve(text.size() + (text.size() / 4));

    for (const char ch : text)
    {
        if (ch == '\n')
        {
            result.append(terminator);
        }
        else
        {
            result.push_back(ch);
        }
    }

    return result;
}

}  // namespace LineEndings
