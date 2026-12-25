#include "BlankLineStructure.h"

#include <boost/range/algorithm/sort.hpp>

#include <cstdint>
#include <string_view>
#include <vector>

#include "tree_sitter/api.h"

#include "TS/NodeTypes.h"
#include "TS/SpanSet.h"

namespace BlankLinesDetail
{

namespace
{

using TS::ByteSpan;

TSNode child_by_field_name(const TSNode node, const std::string_view field_name)
{
    return ts_node_child_by_field_name(node, field_name.data(), static_cast<uint32_t>(field_name.size()));
}

std::string_view node_type(const TSNode node)
{
    return ts_node_type(node);
}

// Nested preprocessor blocks share the "preproc_if..."/"preproc_elif..."/"preproc_else..."
// prefix (aliases inside class bodies and enum lists included).
bool is_preproc_container(const std::string_view type)
{
    return type.starts_with(TS::PREPROC_IF)
        || type.starts_with(TS::PREPROC_ELSE)
        || type.starts_with(TS::PREPROC_ELIF);
}

bool is_declaration_region(const std::string_view type)
{
    return type == TS::TRANSLATION_UNIT
        || type == TS::DECLARATION_LIST
        || type == TS::FIELD_DECLARATION_LIST;
}

bool is_function_name(const std::string_view type)
{
    return type == TS::IDENTIFIER
        || type == TS::FIELD_IDENTIFIER
        || type == TS::QUALIFIED_IDENTIFIER
        || type == TS::DESTRUCTOR_NAME
        || type == TS::OPERATOR_NAME
        || type == TS::TEMPLATE_FUNCTION
        || type == TS::OPERATOR_CAST;
}

bool is_type_specifier_with_body(const TSNode node)
{
    const std::string_view type = node_type(node);

    if (type != TS::CLASS_SPECIFIER
        && type != TS::STRUCT_SPECIFIER
        && type != TS::UNION_SPECIFIER
        && type != TS::ENUM_SPECIFIER)
    {
        return false;
    }

    return !ts_node_is_null(child_by_field_name(node, TS::BODY_FIELD));
}

// pointer_declarator and function_declarator name their inner declarator with
// a field; reference_declarator has only an unnamed inner declarator child.
TSNode declarator_child(const TSNode declarator)
{
    const TSNode by_field = child_by_field_name(declarator, TS::DECLARATOR_FIELD);

    if (!ts_node_is_null(by_field))
    {
        return by_field;
    }

    return ts_node_named_child_count(declarator) > 0 ? ts_node_named_child(declarator, 0) : TSNode{};
}

// A pointer-to-function variable has a parenthesized/pointer declarator as
// the function name: it is a variable, not a function declaration.
bool declares_function(const TSNode node)
{
    TSNode declarator = child_by_field_name(node, TS::DECLARATOR_FIELD);

    // A pointer or reference return type wraps the function declarator:
    // int* f() is pointer_declarator -> function_declarator -> identifier.
    while (!ts_node_is_null(declarator)
        && (node_type(declarator) == TS::POINTER_DECLARATOR
            || node_type(declarator) == TS::REFERENCE_DECLARATOR))
    {
        declarator = declarator_child(declarator);
    }

    // A conversion operator declaration (operator bool() const;) keeps the
    // operator_cast node directly in the declarator field.
    if (!ts_node_is_null(declarator) && node_type(declarator) == TS::OPERATOR_CAST)
    {
        return true;
    }

    if (ts_node_is_null(declarator) || node_type(declarator) != TS::FUNCTION_DECLARATOR)
    {
        return false;
    }

    const TSNode name = child_by_field_name(declarator, TS::DECLARATOR_FIELD);
    return !ts_node_is_null(name) && is_function_name(node_type(name));
}

// A nested class/struct/union/enum inside a class body is a field_declaration
// whose type is the specifier with a body. Any declaration whose type defines
// such a body is a type definition (it takes precedence over the declarator:
// struct S { int x; } s;).
bool declares_type_definition(const TSNode node)
{
    const TSNode type_node = child_by_field_name(node, TS::TYPE_FIELD);
    return !ts_node_is_null(type_node) && is_type_specifier_with_body(type_node);
}

bool has_child_of_type(const TSNode node, const std::string_view wanted)
{
    const uint32_t child_count = ts_node_named_child_count(node);

    for (uint32_t i = 0; i < child_count; ++i)
    {
        if (node_type(ts_node_named_child(node, i)) == wanted)
        {
            return true;
        }
    }

    return false;
}

// template<...> wraps the declaration it applies to as its last named child:
// the item is the declaration itself, not the template header.
TSNode unwrap_template(TSNode node)
{
    while (node_type(node) == TS::TEMPLATE_DECLARATION)
    {
        const uint32_t child_count = ts_node_named_child_count(node);

        if (child_count == 0)
        {
            break;
        }

        node = ts_node_named_child(node, child_count - 1);
    }

    return node;
}

ItemKind classify(const TSNode raw_node)
{
    const TSNode node = unwrap_template(raw_node);
    const std::string_view type = node_type(node);

    if (type == TS::FUNCTION_DEFINITION)
    {
        // "= default" / "= delete" have no body and stay on one line.
        if (has_child_of_type(node, TS::DEFAULT_METHOD_CLAUSE) || has_child_of_type(node, TS::DELETE_METHOD_CLAUSE))
        {
            return ItemKind::SingleLineFunctionDefinition;
        }

        const TSPoint start = ts_node_start_point(node);
        const TSPoint end = ts_node_end_point(node);
        return start.row == end.row ? ItemKind::SingleLineFunctionDefinition : ItemKind::FunctionDefinition;
    }

    if (type == TS::DECLARATION || type == TS::FIELD_DECLARATION)
    {
        if (declares_type_definition(node))
        {
            return ItemKind::TypeDefinition;
        }

        return declares_function(node) ? ItemKind::FunctionDeclaration : ItemKind::Other;
    }

    if (is_type_specifier_with_body(node))
    {
        return ItemKind::TypeDefinition;
    }

    if (type == TS::NAMESPACE_DEFINITION)
    {
        return ItemKind::Namespace;
    }

    if (type == TS::ACCESS_SPECIFIER)
    {
        return ItemKind::AccessSpecifier;
    }

    return ItemKind::Other;
}

// extern "C" { ... } is a header line plus its own declaration scope.
bool has_transparent_body(const TSNode node)
{
    if (node_type(node) != TS::LINKAGE_SPECIFICATION)
    {
        return false;
    }

    const TSNode body = child_by_field_name(node, TS::BODY_FIELD);
    return !ts_node_is_null(body) && node_type(body) == TS::DECLARATION_LIST;
}

void collect_region_items(const TSNode container, const bool preproc, Region& region)
{
    const uint32_t child_count = ts_node_child_count(container);

    for (uint32_t i = 0; i < child_count; ++i)
    {
        const TSNode child = ts_node_child(container, i);

        if (!ts_node_is_named(child))
        {
            continue;
        }

        const std::string_view type = node_type(child);

        if (type == TS::COMMENT)
        {
            continue;
        }

        if (preproc)
        {
            // The macro name and condition belong to the directive line, not to the items.
            const char* const field = ts_node_field_name_for_child(container, i);

            if (field != nullptr)
            {
                const std::string_view field_name(field);

                if (field_name == TS::NAME_FIELD
                    || field_name == TS::CONDITION_FIELD
                    || field_name == TS::ALTERNATIVE_FIELD)
                {
                    continue;
                }
            }
        }

        // A preprocessor block or a braced extern "C" body is an "other" item
        // of this scope (blank lines around it follow the other-declarations
        // count); the items inside it form their own scope.
        if (is_preproc_container(type) || has_transparent_body(child))
        {
            region.items.push_back({ByteSpan{ts_node_start_byte(child), ts_node_end_byte(child)}, ItemKind::Other});
            continue;
        }

        region.items.push_back({ByteSpan{ts_node_start_byte(child), ts_node_end_byte(child)}, classify(child)});
    }
}

struct PendingNode
{
    TSNode node;
    bool in_declaration_scope = false;
};

}  // namespace

void collect_structure(const TSNode root, Structure& structure)
{
    // Explicit stack instead of recursion: deeply nested input must not crash
    // the process with a stack overflow.
    std::vector<PendingNode> pending{{root, false}};

    while (!pending.empty())
    {
        const PendingNode current = pending.back();
        pending.pop_back();

        const TSNode node = current.node;

        if (ts_node_is_null(node))
        {
            continue;
        }

        const std::string_view type = node_type(node);
        const ByteSpan span{ts_node_start_byte(node), ts_node_end_byte(node)};

        if (TS::is_atomic_token(type))
        {
            structure.atomic_token_spans.add(span);

            if (type == TS::COMMENT)
            {
                structure.comment_spans.add(span);
            }

            continue;
        }

        if (type == TS::COMPOUND_STATEMENT)
        {
            structure.blocks.push_back({span, true});
        }
        else if (TS::is_block_node(type))
        {
            structure.blocks.push_back({span, false});
        }

        // Preprocessor blocks are declaration scopes only when they sit in a
        // declaration scope: #if inside a function body is code, not declarations.
        const bool preproc = is_preproc_container(type);
        const bool region_node = is_declaration_region(type) || (preproc && current.in_declaration_scope);

        if (region_node)
        {
            structure.regions.emplace_back();
            collect_region_items(node, preproc, structure.regions.back());
        }

        const uint32_t child_count = ts_node_child_count(node);
        for (uint32_t i = 0; i < child_count; ++i)
        {
            pending.push_back({ts_node_child(node, i), region_node});
        }
    }

    boost::range::sort(structure.blocks, [](const Block& lhs, const Block& rhs) { return lhs.span.start < rhs.span.start; });
}

}  // namespace BlankLinesDetail
