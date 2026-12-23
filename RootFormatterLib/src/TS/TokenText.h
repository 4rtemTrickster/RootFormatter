#pragma once

#include <string_view>

/**
 * @brief Text of C++ lexical elements that are not named nodes.
 *
 * tree-sitter exposes comments, line breaks and whitespace only as anonymous
 * tokens or extras. The passes that inspect the source text by hand share this
 * table instead of repeating the literals.
 */
namespace TS
{

inline constexpr std::string_view NEW_LINE = "\n";
inline constexpr std::string_view CRLF     = "\r\n";

inline constexpr std::string_view LINE_COMMENT        = "//";
inline constexpr std::string_view BLOCK_COMMENT_START = "/*";
inline constexpr std::string_view BLOCK_COMMENT_END   = "*/";

}  // namespace TS
