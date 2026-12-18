#pragma once

#include <string_view>

#include "Settings/Settings.h"

namespace LineEndings
{

enum class LineEnding
{
    Lf,
    Crlf,
};

/**
 * @brief Line ending summary of the source text.
 */
struct DetectedEndings
{
    /**
     * @brief Most common ending; LF on a tie.
     */
    LineEnding dominant = LineEnding::Lf;
    /**
     * @brief Whether at least one CRLF ending was seen.
     */
    bool has_crlf = false;
    /**
     * @brief Whether a lone LF exists (not the second half of CRLF).
     */
    bool has_lf = false;
};

/**
 * @brief Counts line endings in the source text.
 * @param source_code C++ source text.
 * @return Line ending summary.
 */
[[nodiscard]]
DetectedEndings Detect(std::string_view source_code);

/**
 * @brief Line terminator for a line given the setting and the source summary.
 * @param line Source text line.
 * @param detected Line ending summary of the source.
 * @param style Line ending style (Lf / Crlf / Keep / Normalize).
 * @return Line terminator. keep: the line keeps its own ending; if the file
 * is uniform, its style is preserved entirely, including lines inserted
 * by the formatter.
 */
[[nodiscard]]
std::string_view Terminator(std::string_view line, const DetectedEndings& detected, LineEndingStyle style);

/**
 * @brief The ending the line had in the text ("\r\n" if it ended with CR).
 * @param line Source text line.
 * @return The line's own ending.
 */
[[nodiscard]]
std::string_view OwnTerminator(std::string_view line);

/**
 * @brief Replaces the trailing LF of every line with terminator.
 * @param text Text to process.
 * @param terminator Line terminator ("\n" or "\r\n").
 * @return Text with line endings replaced. Line content is not touched:
 * any '\n' in it can only be a line ending, because formatting
 * is done line by line.
 */
[[nodiscard]]
std::string Apply(std::string text, std::string_view terminator);

}  // namespace LineEndings
