#pragma once

#include <cstddef>
#include <string>
#include <vector>

namespace TextEdits
{

/**
 * @brief Replacement of the source range [start, end) with text.
 */
struct Edit
{
    std::size_t start = 0;
    std::size_t end   = 0;
    std::string text;
};

/**
 * @brief Applies non-overlapping edits in a single forward pass over the source.
 * @param source Source text.
 * @param edits List of edits sorted by start. When starts are equal,
 * the original order is preserved.
 * @return Text after all edits are applied.
 */
[[nodiscard]]
std::string Apply(const std::string& source, std::vector<Edit> edits);

/**
 * @brief true if at least one edit inserts a newline.
 * @param edits List of edits.
 * @return true if at least one edit contains '\n'.
 */
[[nodiscard]]
bool InsertsNewline(const std::vector<Edit>& edits);

}  // namespace TextEdits
