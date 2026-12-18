#pragma once

#include <string>
#include <string_view>

#include "Settings/Settings.h"

namespace EndOfFile
{

/**
 * @brief Applies the final newline style to the formatted text.
 * @param text Formatted text.
 * @param style Final newline style: Keep leaves the text as is, Add ends it
 * with exactly one line break, Remove ends it without a line break.
 * @param terminator Line terminator ("\n" or "\r\n") used by Add.
 * @return Text with the requested end of file. Empty text stays empty.
 */
[[nodiscard]]
std::string Apply(std::string text, FinalNewlineStyle style, std::string_view terminator);

}  // namespace EndOfFile
