#include "LineEndings.h"

#include <cstddef>
#include <string>
#include <string_view>

namespace
{

constexpr std::string_view LF_TEXT   = "\n";
constexpr std::string_view CRLF_TEXT = "\r\n";

}  // namespace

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
        return LF_TEXT;

    case LineEndingStyle::Crlf:
        return CRLF_TEXT;

    case LineEndingStyle::Normalize:
        return detected.dominant == LineEnding::Crlf ? CRLF_TEXT : LF_TEXT;

    case LineEndingStyle::Keep:
        // Однородный файл сохраняет стиль целиком: вставленные форматированием
        // строки тоже получают его окончание.
        if (detected.has_crlf && !detected.has_lf)
        {
            return CRLF_TEXT;
        }

        if (!detected.has_crlf)
        {
            return LF_TEXT;
        }

        // Смешанный файл: каждая строка сохраняет своё окончание.
        return OwnTerminator(line);
    }

    return LF_TEXT;
}

std::string_view OwnTerminator(const std::string_view line)
{
    return (!line.empty() && line.back() == '\r') ? CRLF_TEXT : LF_TEXT;
}

std::string Apply(std::string text, const std::string_view terminator)
{
    if (terminator == LF_TEXT)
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
