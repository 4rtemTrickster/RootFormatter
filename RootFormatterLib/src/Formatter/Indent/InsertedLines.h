#pragma once

#include <cstddef>
#include <string>
#include <vector>

/**
 * @brief Internal indentation helpers.
 */
namespace IndentDetail
{

/**
 * @brief Finds starts of lines in the formatted text that were absent in the source.
 * @param original Source text.
 * @param formatted Text after the passes that can insert lines.
 * @return Byte offsets of inserted line starts.
 */
std::vector<std::size_t> detect_inserted_line_starts
(
      const std::string& original
    , const std::string& formatted
);

}  // namespace IndentDetail
