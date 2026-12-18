#pragma once

#include <string>

#include "Settings/Settings.h"
#include "TS/Types.h"

namespace BraceLayout
{

/**
 * @brief Brace layout result: the new text and whether at least
 * one edit inserted a newline (needed for indent detection in keep mode).
 */
struct LayoutResult
{
    std::string source_code;
    bool inserted_newline = false;
};

/**
 * @brief Rearranges braces of multiline blocks to match the given style.
 * @param source_code C++ source text.
 * @param root tree-sitter parse tree root node.
 * @param style Desired brace style (Leave / Attach / Allman).
 * @return The source unchanged if there is nothing to rearrange.
 */
[[nodiscard]]
LayoutResult ApplyMultilineStyle(const std::string& source_code, TSNode root, BraceStyle style);

/**
 * @brief Rearranges single-line blocks like header { ... } to match the given style.
 * @param source_code C++ source text.
 * @param root tree-sitter parse tree root node.
 * @param style Desired brace style (Leave / Attach / Allman).
 * @return The source unchanged if there is nothing to rearrange.
 */
[[nodiscard]]
LayoutResult ApplySingleLineStyle(const std::string& source_code, TSNode root, BraceStyle style);

}  // namespace BraceLayout
