#pragma once

#include <cstddef>
#include <string>
#include <string_view>

/**
 * @brief Internal helpers of the brace layout pass.
 */
namespace BraceDetail
{

inline constexpr std::size_t NOT_FOUND = std::string::npos;

inline constexpr std::string_view LINE_COMMENT        = "//";
inline constexpr std::string_view BLOCK_COMMENT_START = "/*";
inline constexpr std::string_view BLOCK_COMMENT_END   = "*/";

bool is_horizontal_space(char ch);

std::string_view trim_horizontal(std::string_view text);

bool is_space_between(const std::string& source, std::size_t begin, std::size_t end);

std::size_t line_start_of(const std::string& source, std::size_t position);

std::size_t line_end_of(const std::string& source, std::size_t position);

// The brace position is the first non-space on the line.
bool is_at_line_start(const std::string& source, std::size_t position);

// After the brace only spaces or a comment until the line end.
bool is_at_line_end(const std::string& source, std::size_t position);

}  // namespace BraceDetail
