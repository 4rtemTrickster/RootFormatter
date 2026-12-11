#pragma once

#include <cstdint>

#include <tree_sitter/api.h>

namespace TS
{

/// Самый глубокий узел, содержащий position.
[[nodiscard]]
TSNode find_node_at(TSNode node, uint32_t position);

/// Находится ли узел (или кто-то из его предков) внутри аргумента препроцессора.
[[nodiscard]]
bool is_inside_preproc_arg(TSNode node);

}  // namespace TS
