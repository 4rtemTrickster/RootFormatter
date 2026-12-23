#pragma once

#include <cstddef>
#include <optional>
#include <string_view>

#include "Settings/Settings.h"
#include "TS/SpanSet.h"

namespace IndentDetection
{

/**
 * @brief Indent style detected from the text: character and size.
 */
struct DetectedIndent
{
    IndentStyle style = IndentStyle::Spaces;
    std::size_t size  = Settings::DEFAULT_INDENT_SIZE;
};

/**
 * @brief Determines the most common indent character over non-empty lines and the
 * size from the most common indent growth step (otherwise the GCD of widths).
 * Mixed indents ("\t  ") are not counted, and neither are lines that start
 * inside a multiline token (raw string, block comment): their indentation is
 * token content, not code structure.
 * @param source_code C++ source text.
 * @param atomic_token_spans Finalized spans of tokens whose content must not change.
 * @return The detected indent style, or nullopt if there is no unambiguous
 * pure indent in the text.
 */
[[nodiscard]]
std::optional<DetectedIndent> Detect(std::string_view source_code, const TS::SpanSet& atomic_token_spans);

}  // namespace IndentDetection

