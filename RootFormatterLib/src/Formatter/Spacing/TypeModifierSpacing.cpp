#include "TypeModifierSpacing.h"

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "tree_sitter/api.h"

namespace SpacingDetail
{

namespace
{

bool is_modifier_token(const std::string_view type)
{
    return type == TS::STAR || type == TS::AMP || type == TS::AMP_AMP;
}

bool is_modifier_declarator(const std::string_view type)
{
    return type == TS::POINTER_DECLARATOR
        || type == TS::REFERENCE_DECLARATOR
        || type == TS::ABSTRACT_POINTER_DECLARATOR
        || type == TS::ABSTRACT_REFERENCE_DECLARATOR;
}

bool is_parameter_declaration(const std::string_view type)
{
    return type == TS::PARAMETER_DECLARATION
        || type == TS::OPTIONAL_PARAMETER_DECLARATION
        || type == TS::VARIADIC_PARAMETER_DECLARATION;
}

// The declarator carries a function type (int& f(), operator int&()): the
// modifier belongs to a return type.
bool contains_function_declarator(const TSNode node)
{
    std::vector<TSNode> pending{node};

    while (!pending.empty())
    {
        const TSNode current = pending.back();
        pending.pop_back();

        const std::string_view type = ts_node_type(current);

        if (type == TS::FUNCTION_DECLARATOR || type == TS::ABSTRACT_FUNCTION_DECLARATOR)
        {
            return true;
        }

        const uint32_t child_count = ts_node_child_count(current);
        for (uint32_t i = 0; i < child_count; ++i)
        {
            pending.push_back(ts_node_child(current, i));
        }
    }

    return false;
}

/**
 * @brief Semantic location of a modifier, by the nearest meaningful ancestor.
 */
enum class ModifierContext
{
    None,
    Variables,
    Parameters,
    ReturnType,
};

ModifierContext modifier_context(const TSNode node)
{
    for (TSNode current = ts_node_parent(node); !ts_node_is_null(current); current = ts_node_parent(current))
    {
        const std::string_view type = ts_node_type(current);

        if (is_parameter_declaration(type))
        {
            return ModifierContext::Parameters;
        }

        if (type == TS::TRAILING_RETURN_TYPE)
        {
            return ModifierContext::ReturnType;
        }

        // A cast, sizeof, new-expression or alias type: no readable location.
        if (type == TS::CAST_EXPRESSION || type == TS::SIZEOF_EXPRESSION || type == TS::NEW_EXPRESSION
            || type == TS::ALIAS_DECLARATION || type == TS::TYPE_DEFINITION)
        {
            return ModifierContext::None;
        }

        if (type == TS::TYPE_DESCRIPTOR)
        {
            const TSNode parent = ts_node_parent(current);

            if (!ts_node_is_null(parent) && std::string_view(ts_node_type(parent)) == TS::TRAILING_RETURN_TYPE)
            {
                return ModifierContext::ReturnType;
            }

            // Otherwise keep climbing: a template argument type belongs to its
            // declaration, while a cast/sizeof/alias type is rejected above.
            continue;
        }

        // Inside a function body. Declarations of the body are met earlier in
        // the walk, so only expressions and lambdas reach this boundary.
        if (type == TS::COMPOUND_STATEMENT)
        {
            return ModifierContext::None;
        }

        // The nearest enclosing declaration decides: int& f() wraps the
        // function declarator, so the function is a descendant, not an
        // ancestor (unlike a function pointer variable).
        if (type == TS::DECLARATION || type == TS::FIELD_DECLARATION || type == TS::FOR_RANGE_LOOP || type == TS::FUNCTION_DEFINITION)
        {
            return contains_function_declarator(node) ? ModifierContext::ReturnType : ModifierContext::Variables;
        }
    }

    return ModifierContext::None;
}

TypeModifierSpacing context_style(const TypeModifierSpacingSettings& settings, const ModifierContext context)
{
    switch (context)
    {
    case ModifierContext::Variables:
        return settings.variables;
    case ModifierContext::Parameters:
        return settings.parameters;
    case ModifierContext::ReturnType:
        return settings.return_type;
    case ModifierContext::None:
        break;
    }

    return TypeModifierSpacing::Keep;
}

// Normalizes the two gaps next to one modifier token:
//   before: none (Left) or one space (Middle, Right)
//   after:  one space (Left, Middle) or none (Right)
// Only gaps between the modifier and a named token are touched: gaps next to
// punctuation belong to the bracket, comma or operator passes.

// First and last leaf tokens of a subtree.
TSNode first_token(TSNode node)
{
    while (ts_node_child_count(node) > 0)
    {
        node = ts_node_child(node, 0);
    }

    return node;
}

TSNode last_token(TSNode node)
{
    while (ts_node_child_count(node) > 0)
    {
        node = ts_node_child(node, ts_node_child_count(node) - 1);
    }

    return node;
}

// The closest tokens in source order: the modifier may be wrapped in
// declarator nodes (e.g. init_declarator), so the search climbs to the
// enclosing nodes until a sibling is found.
std::optional<TSNode> previous_token(const TSNode node)
{
    for (TSNode current = node; !ts_node_is_null(current); current = ts_node_parent(current))
    {
        const TSNode previous = ts_node_prev_sibling(current);

        if (!ts_node_is_null(previous))
        {
            return last_token(previous);
        }
    }

    return std::nullopt;
}

std::optional<TSNode> next_token(const TSNode node)
{
    for (TSNode current = node; !ts_node_is_null(current); current = ts_node_parent(current))
    {
        const TSNode next = ts_node_next_sibling(current);

        if (!ts_node_is_null(next))
        {
            return first_token(next);
        }
    }

    return std::nullopt;
}

// Tokens whose gap before a modifier is owned by another pass (brackets,
// commas, scope resolution) or must not be joined (comments): in these
// positions there is no type on the left to attach the modifier to.
bool blocks_gap_before(const std::string_view type)
{
    return type == TS::OPEN_PAREN
        || type == TS::COMMA
        || type == TS::SCOPE
        || type == TS::COMMENT
        || type == TS::LESS
        || type == TS::EQUAL
        || type == TS::QUESTION
        || type == TS::COLON
        || type == TS::SEMICOLON
        || type == TS::OPEN_BRACE
        || type == TS::CLOSE_BRACE
        || type == TS::OPEN_BRACKET
        || type == TS::CLOSE_BRACKET;
}

// Same for the gap after a modifier: next to these tokens no space is added
// or removed (vector<int*>, f(int&), int *a, b).
bool blocks_gap_after(const std::string_view type)
{
    return type == TS::OPEN_PAREN
        || type == TS::CLOSE_PAREN
        || type == TS::COMMA
        || type == TS::COMMENT
        || type == TS::GREATER
        || type == TS::EQUAL
        || type == TS::COLON
        || type == TS::SEMICOLON
        || type == TS::OPEN_BRACE
        || type == TS::CLOSE_BRACE
        || type == TS::OPEN_BRACKET
        || type == TS::CLOSE_BRACKET;
}

void collect_modifier_gap_edits
(
      const std::string& source
    , const TSNode node
    , const TypeModifierSpacing style
    , const SpanSet& skip_spans
    , std::vector<Edit>& edits
)
{
    if (style == TypeModifierSpacing::Keep)
    {
        return;
    }

    TSNode modifier{};
    const uint32_t child_count = ts_node_child_count(node);
    for (uint32_t i = 0; i < child_count; ++i)
    {
        const TSNode child = ts_node_child(node, i);

        if (!ts_node_is_named(child) && is_modifier_token(ts_node_type(child)))
        {
            modifier = child;
            break;
        }
    }

    if (ts_node_is_null(modifier))
    {
        return;
    }

    const std::optional<TSNode> before = previous_token(modifier);
    const std::optional<TSNode> after = next_token(modifier);

    // The style relates the modifier to a type on the left and a name on the
    // right. Without a type on the left (after '(' or ',') it attaches to the
    // name: int (*fp)(int), int *a, *b.
    const bool type_on_the_left = before && !blocks_gap_before(ts_node_type(*before));

    if (type_on_the_left)
    {
        // Chained modifiers stay together: int*& x, not int* & x.
        const bool chain = is_modifier_token(ts_node_type(*before));
        const bool want_space = !chain && style != TypeModifierSpacing::Left;

        add_gap_edit(source, ts_node_end_byte(*before), ts_node_start_byte(modifier), want_space, skip_spans, edits);
    }

    if (after && !blocks_gap_after(ts_node_type(*after)))
    {
        const bool chain = is_modifier_token(ts_node_type(*after));
        const bool want_space = type_on_the_left && !chain && style != TypeModifierSpacing::Right;

        add_gap_edit(source, ts_node_end_byte(modifier), ts_node_start_byte(*after), want_space, skip_spans, edits);
    }
}

}  // namespace

void collect_type_modifier_edits
(
      const std::string& source
    , const TSNode root
    , const TypeModifierSpacingSettings& settings
    , const SpanSet& skip_spans
    , std::vector<Edit>& edits
)
{
    if (!settings.has_value())
    {
        return;
    }

    std::vector<TSNode> pending{root};

    while (!pending.empty())
    {
        const TSNode node = pending.back();
        pending.pop_back();

        if (ts_node_is_null(node))
        {
            continue;
        }

        const std::string_view type = ts_node_type(node);

        if (is_atomic_token(type) || (is_preproc_node(type) && !is_preproc_container(type)))
        {
            continue;
        }

        if (is_modifier_declarator(type))
        {
            collect_modifier_gap_edits(source, node, context_style(settings, modifier_context(node)), skip_spans, edits);
        }

        const uint32_t child_count = ts_node_child_count(node);
        for (uint32_t i = 0; i < child_count; ++i)
        {
            pending.push_back(ts_node_child(node, i));
        }
    }
}

}  // namespace SpacingDetail
