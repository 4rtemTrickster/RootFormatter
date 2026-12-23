#pragma once

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

#include "tree_sitter/api.h"

#include "Settings/Settings.h"
#include "TS/SpanSet.h"

/**
 * @brief Internal indentation helpers.
 */
namespace IndentDetail
{

// Last preserved line inside a namespace: its actual indent and
// computed level. Inserted lines get an indent offset
// relative to this baseline, so they match the surroundings whatever they are.
struct KeepBaseline
{
    std::string prefix;
    int level = 0;
    bool valid = false;
};

/**
 * @brief Formats one source line: trims it and recomputes its indent.
 * @param line Line text without the terminator.
 * @param line_offset Byte offset of the line start in the whole source.
 * @param block_spans Block (brace) spans.
 * @param statement_spans Unbraced statement body spans.
 * @param plain_continuation_spans Continuation spans without nested blocks.
 * @param block_containing_continuation_spans Continuation spans with a block inside.
 * @param atomic_token_spans Spans of tokens whose content must not change.
 * @param preproc_arg_spans Preprocessor argument spans.
 * @param namespace_spans Namespace definition spans.
 * @param access_specifier_spans Access specifier spans.
 * @param inserted_line_starts Starts of lines inserted by earlier passes.
 * @param keep_baseline Baseline of the last preserved namespace line.
 * @param settings Effective formatting settings.
 * @param inserted_settings Settings for lines inserted by earlier passes.
 * @return The formatted line, including the trailing newline.
 */
std::string format_line
(
      std::string_view line
    , std::size_t line_offset
    , const TS::SpanSet& block_spans
    , const TS::SpanSet& statement_spans
    , const TS::SpanSet& plain_continuation_spans
    , const TS::SpanSet& block_containing_continuation_spans
    , const TS::SpanSet& atomic_token_spans
    , const TS::SpanSet& preproc_arg_spans
    , const TS::SpanSet& namespace_spans
    , const TS::SpanSet& access_specifier_spans
    , const std::vector<std::size_t>& inserted_line_starts
    , KeepBaseline& keep_baseline
    , const Settings& settings
    , const Settings& inserted_settings
);

}  // namespace IndentDetail
