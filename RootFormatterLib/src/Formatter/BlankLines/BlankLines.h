#pragma once

#include <string>

#include "Settings/Settings.h"
#include "TS/Types.h"

namespace BlankLines
{

/**
 * @brief Normalizes runs of blank lines according to the blank line settings.
 * @param source_code C++ source text.
 * @param root tree-sitter parse tree root node.
 * @param settings Formatting settings.
 * @return Text with the blank line runs normalized. Only whole blank lines
 * are removed or inserted; every other character is kept. Runs at the start
 * and at the end of the file are left alone (the end of file belongs to
 * the final newline pass).
 */
[[nodiscard]]
std::string Apply(const std::string& source_code, TSNode root, const Settings& settings);

}  // namespace BlankLines
