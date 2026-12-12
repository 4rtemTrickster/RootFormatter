#pragma once

#include <cstdint>

#include <tree_sitter/api.h>

namespace TS
{

/// Самый глубокий узел, содержащий position.
[[nodiscard]]
TSNode find_node_at(TSNode node, uint32_t position);

}  // namespace TS
