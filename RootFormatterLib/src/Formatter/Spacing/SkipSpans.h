#pragma once

#include <string_view>

#include "tree_sitter/api.h"

#include "TS/SpanSet.h"

namespace SpacingDetail
{

/**
 * @brief Collects spans the spacing passes must not touch.
 * @param source Source text.
 * @param root Root of the parse tree.
 * @param skip_spans Set receiving atomic token and preprocessor directive spans.
 */
void collect_skip_spans(std::string_view source, TSNode root, TS::SpanSet& skip_spans);

}  // namespace SpacingDetail
