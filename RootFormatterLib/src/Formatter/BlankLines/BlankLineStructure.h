#pragma once

#include <vector>

#include "tree_sitter/api.h"

#include "TS/SpanSet.h"

/**
 * @brief Internal helpers of the blank line pass.
 */
namespace BlankLinesDetail
{

/// A braced block: decides whether blank lines inside it are code or declarations.
struct Block
{
    TS::ByteSpan span;
    bool is_code = false;
};

/**
 * @brief What kind of declaration an item is; picks its "around" count.
 */
enum class ItemKind
{
    FunctionDefinition,
    SingleLineFunctionDefinition,
    FunctionDeclaration,
    TypeDefinition,
    Namespace,
    AccessSpecifier,
    Other,
};

/**
 * @brief A declaration, definition or access specifier at a declaration scope.
 */
struct Item
{
    TS::ByteSpan span;
    ItemKind kind = ItemKind::Other;
};

/**
 * @brief Items sharing one declaration scope (file, namespace, class,
 * preprocessor branch); only neighbours inside a region are compared.
 */
struct Region
{
    std::vector<Item> items;
};

/**
 * @brief What the blank line pass needs to know about the source.
 */
struct Structure
{
    /// Comments: blank lines next to a comment keep the author's layout.
    TS::SpanSet comment_spans;
    /// Comments and literals: empty-looking lines inside them are token content.
    TS::SpanSet atomic_token_spans;
    /// Braced blocks sorted by start.
    std::vector<Block> blocks;
    /// Declaration scopes.
    std::vector<Region> regions;
};

/**
 * @brief Collects the spans, blocks and declaration items of the tree.
 * @param root Root of the parse tree.
 * @param structure Output; the caller finalizes its span sets.
 */
void collect_structure(TSNode root, Structure& structure);

}  // namespace BlankLinesDetail
