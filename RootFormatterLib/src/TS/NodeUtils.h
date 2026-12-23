#pragma once

#include <cstdint>

#include <tree_sitter/api.h>

namespace TS
{

/**
 * @brief The deepest node containing position.
 * @param node tree-sitter parse tree node to traverse.
 * @param position Byte position in the source text.
 * @return The deepest node containing the given position.
 */
[[nodiscard]]
TSNode find_node_at(TSNode node, uint32_t position);

}  // namespace TS
