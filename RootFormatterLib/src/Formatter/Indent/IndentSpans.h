#pragma once

#include "tree_sitter/api.h"

#include "TS/SpanSet.h"

/**
 * @brief Internal indentation helpers.
 */
namespace IndentDetail
{

/**
 * @brief Collects the spans the indentation pass reasons about.
 * @param root Root of the parse tree.
 * @param block_spans Block (brace) spans.
 * @param statement_spans Unbraced statement body spans.
 * @param continuation_spans Continuation construct spans.
 * @param atomic_token_spans Spans of tokens whose content must not change.
 * @param preproc_arg_spans Preprocessor argument spans.
 * @param namespace_spans Namespace definition spans.
 * @param access_specifier_spans Access specifier spans.
 */
void collect_spans
(
      TSNode root
    , TS::SpanSet& block_spans
    , TS::SpanSet& statement_spans
    , TS::SpanSet& continuation_spans
    , TS::SpanSet& atomic_token_spans
    , TS::SpanSet& preproc_arg_spans
    , TS::SpanSet& namespace_spans
    , TS::SpanSet& access_specifier_spans
);

/**
 * @brief Collects spans of tokens whose content must not change (comments, literals).
 * @param root Root of the parse tree.
 * @param atomic_token_spans Output span set; the caller finalizes it.
 */
void collect_atomic_token_spans(TSNode root, TS::SpanSet& atomic_token_spans);

}  // namespace IndentDetail
