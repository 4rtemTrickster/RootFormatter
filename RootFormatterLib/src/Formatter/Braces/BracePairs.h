#pragma once

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

#include "tree_sitter/api.h"

#include "BraceText.h"
#include "Formatter/TextEdits.h"
#include "TS/SpanSet.h"

/**
 * @brief Internal helpers of the brace layout pass.
 */
namespace BraceDetail
{

struct BracePair
{
    std::size_t open  = 0;
    std::size_t close = 0;
};

/**
 * @brief Collects brace pairs of all block nodes in the tree.
 * @param root Root of the parse tree.
 * @param pairs Output list of brace pairs.
 */
void collect_brace_pairs(TSNode root, std::vector<BracePair>& pairs);

/**
 * @brief Collects comment and preprocessor argument spans in one traversal.
 * "Is the position inside" checks then run in O(log n) instead of walking
 * up parents (ts_node_parent descends from the root on every step).
 * @param root Root of the parse tree.
 * @param comment_spans Comment spans.
 * @param preproc_arg_spans Preprocessor argument spans.
 */
void collect_context_spans(TSNode root, TS::SpanSet& comment_spans, TS::SpanSet& preproc_arg_spans);

/**
 * @brief Position of the else/catch/while keyword right after close on the same line.
 * @param source Source text.
 * @param close Offset of the closing brace.
 * @return Keyword position, or nullopt when there is none.
 */
std::optional<std::size_t> chain_keyword_after(const std::string& source, std::size_t close);

bool is_multiline(const std::string& source, const BracePair& pair);

bool has_content_between(const std::string& source, const BracePair& pair);

/**
 * @brief Joins close with else/catch/while that starts the next line.
 * @param source Source text.
 * @param root Root of the parse tree.
 * @param preproc_arg_spans Preprocessor argument spans.
 * @param close Offset of the closing brace.
 * @param edits Output edit list.
 */
void add_chain_join_edit
(
      const std::string& source
    , TSNode root
    , const TS::SpanSet& preproc_arg_spans
    , std::size_t close
    , std::vector<TextEdits::Edit>& edits
);

}  // namespace BraceDetail
