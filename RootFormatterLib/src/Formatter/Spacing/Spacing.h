#pragma once

#include <string>

#include "Settings/Settings.h"
#include "TS/Types.h"

namespace Spacing
{

/**
 * @brief Normalizes horizontal gaps between tokens according to spacing settings.
 * @param source_code C++ source text.
 * @param root tree-sitter parse tree root node.
 * @param settings Formatting settings.
 * @return Formatted text. No newlines are inserted or removed.
 */
[[nodiscard]]
std::string Apply(const std::string& source_code, TSNode root, const Settings& settings);

}  // namespace Spacing
