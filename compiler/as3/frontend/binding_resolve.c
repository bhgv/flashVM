/* Copyright (c) 2026 bhgv
 * EN: Resolve AS3 name uses against lexical scopes, imports and namespace directives.
 * RU: Разрешать обращения AS3 к именам по областям, импортам и директивам пространств имён.
 */
#include "binding_internal.h"
#include <stdlib.h>
#include <string.h>


/* EN: Return an empty unsuccessful lookup result.
 * RU: Вернуть пустой результат поиска имени. */
static As3Binding missing(void)
{
    return as3_bind_result(AS3_BINDING_UNRESOLVED, AS3_SYNTAX_NONE, AS3_SYNTAX_NONE);
}


/* EN: Store result while preserving the node's recorded lexical scope.
 * RU: Записать результат, сохранив лексическую область узла. */
static void store(As3BindState *state, size_t index, As3Binding result)
{
    result.scope = state->program->bindings[index].scope;
    state->program->bindings[index] = result;
}


/* EN: Merge two applicable candidates, distinguishing absence and ambiguity.
 * RU: Объединить два результата поиска, различая отсутствие и неоднозначность. */
static As3Binding merge(As3Binding first, As3Binding second)
{
    if (first.kind == AS3_BINDING_UNRESOLVED)
    {
        return second;
    }
    if (second.kind == AS3_BINDING_UNRESOLVED)
    {
        return first;
    }
    if (first.kind == second.kind && first.target == second.target)
    {
        return first;
    }
    return as3_bind_result(AS3_BINDING_AMBIGUOUS, AS3_SYNTAX_NONE, AS3_SYNTAX_NONE);
}


/* EN/RU: See binding_internal.h. / См. binding_internal.h. */
As3Binding as3_bind_qualified(As3BindState *state, const char *name, size_t scope)
{
    if (!name)
    {
        return missing();
    }
    As3Binding result = as3_bind_lookup(state, state->program->syntax.count + 1, 0, name, scope);
    if (result.kind == AS3_BINDING_UNRESOLVED && state->options && state->options->resolve)
    {
        size_t id = AS3_SYNTAX_NONE;
        if (state->options->resolve(state->options->user, name, &id) == 1 && id != AS3_SYNTAX_NONE)
        {
            result = as3_bind_result(AS3_BINDING_EXTERNAL, id, AS3_SYNTAX_NONE);
        }
    }
    return result;
}


/* EN: Try the imports in scope. Prefer a named import over wildcard candidates.
 * RU: Проверить импорты области scope. Именной импорт имеет приоритет над импортом со звёздочкой. */
static As3Binding imports(As3BindState *state, size_t scope, const char *name, int wildcards)
{
    As3Binding result = missing();
    size_t explicit_site = AS3_SYNTAX_NONE;
    for (size_t id = state->sites[scope].imports; id && !state->exhausted; id = state->sites[id].next)
    {
        const char *imported = as3_bind_name(state, id - 1);
        if (!imported)
        {
            break;
        }
        const char *dot = strrchr(imported, '.');
        const char *tail = dot ? dot + 1 : imported;
        if (!strcmp(name, tail))
        {
            explicit_site = id - 1;
            As3Binding candidate = state->program->bindings[id - 1];
            candidate.via = explicit_site;
            result = merge(result, candidate);
        }
    }
    if (explicit_site != AS3_SYNTAX_NONE)
    {
        if (result.kind == AS3_BINDING_UNRESOLVED)
        {
            result.via = explicit_site;
        }
        return result;
    }
    for (size_t id = state->sites[scope].imports; wildcards && id && !state->exhausted; id = state->sites[id].next)
    {
        const char *imported = as3_bind_name(state, id - 1);
        const char *dot = imported ? strrchr(imported, '.') : NULL;
        if (dot && !strcmp(dot + 1, "*"))
        {
            char *qualified = as3_bind_join(state, imported, (size_t)(dot - imported), name);
            As3Binding candidate = as3_bind_qualified(state, qualified, scope);
            free(qualified);
            candidate.via = id - 1;
            result = merge(result, candidate);
        }
    }
    return result;
}


/* EN: Find a namespace declaration without looking through its initializer.
 * RU: Найти декларацию пространства имён без просмотра её инициализатора. */
static As3Binding namespace_definition(As3BindState *state, const char *name, size_t scope)
{
    const As3SyntaxNode *items = state->program->syntax.items;
    if (!name)
    {
        return missing();
    }
    if (strchr(name, '.'))
    {
        As3Binding result = as3_bind_qualified(state, name, scope);
        if (result.kind == AS3_BINDING_LOCAL && items[result.target].kind != AS3_NODE_NAMESPACE)
        {
            return missing();
        }
        return result;
    }
    const size_t start = scope;
    for (;; scope = state->sites[scope].outer)
    {
        As3Binding result = as3_bind_lookup(state, scope, 0, name, start);
        if (result.kind == AS3_BINDING_UNRESOLVED)
        {
            result = imports(state, scope, name, 0);
        }
        if (result.kind == AS3_BINDING_LOCAL || result.kind == AS3_BINDING_CAPTURE)
        {
            return items[result.target].kind == AS3_NODE_NAMESPACE ? result : missing();
        }
        if (!scope || result.kind != AS3_BINDING_UNRESOLVED || result.via != AS3_SYNTAX_NONE)
        {
            return result;
        }
    }
}


/* EN/RU: See binding_internal.h. / См. binding_internal.h. */
As3Binding as3_bind_namespace(As3BindState *state, const char *name, size_t scope)
{
    const As3SyntaxTree *syntax = &state->program->syntax;
    As3Binding result = namespace_definition(state, name, scope);
    for (size_t count = 0; result.kind == AS3_BINDING_LOCAL || result.kind == AS3_BINDING_CAPTURE; ++count)
    {
        const As3SyntaxNode *declaration = &syntax->items[result.target];
        const size_t alias = declaration->first_child;
        if (alias == AS3_SYNTAX_NONE || syntax->items[alias].kind != AS3_NODE_QUALIFIED_NAME)
        {
            break;
        }
        if (count == syntax->count)
        {
            return missing();
        }
        result = namespace_definition(state, as3_bind_name(state, alias), state->sites[result.target + 1].outer);
    }
    return result;
}


/* EN: Merge the definitions in namespaces opened in scope into an ordinary lexical result.
 * RU: Добавить к обычному лексическому результату определения из открытых пространств области scope. */
static As3Binding opened(As3BindState *state, size_t scope, size_t start, const char *name, As3Binding result)
{
    for (size_t id = start;; id = state->sites[id].outer)
    {
        for (size_t use = state->sites[id].uses; use; use = state->sites[use].next)
        {
            const As3Binding namespace = state->program->bindings[use - 1];
            if (namespace.kind == AS3_BINDING_LOCAL || namespace.kind == AS3_BINDING_CAPTURE)
            {
                As3Binding candidate = as3_bind_lookup(state, scope, namespace.target + 1, name, start);
                result = merge(result, candidate);
            }
        }
        if (!id)
        {
            return result;
        }
    }
}


/* EN: Resolve a name from within start, either unqualified or in one known namespace.
 * type_name keeps compile-time type names outside dynamic with lookup.
 * RU: Найти имя из области start без уточнения либо в заданном пространстве.
 * type_name исключает динамический поиск with для имён типов. */
static As3Binding lexical(As3BindState *state, size_t start, size_t ns, const char *name, int type_name)
{
    const As3SyntaxNode *items = state->program->syntax.items;
    if (!name)
    {
        return missing();
    }
    for (size_t scope = start;; scope = state->sites[scope].outer)
    {
        if (scope && items[scope - 1].kind == AS3_NODE_WITH && !type_name)
        {
            return as3_bind_result(AS3_BINDING_DYNAMIC, AS3_SYNTAX_NONE, AS3_SYNTAX_NONE);
        }
        As3Binding result = as3_bind_lookup(state, scope, ns, name, start);
        if (!ns)
        {
            result = opened(state, scope, start, name, result);
        }
        if (result.kind != AS3_BINDING_UNRESOLVED)
        {
            return result;
        }
        if (!ns)
        {
            result = imports(state, scope, name, 1);
            if (result.kind != AS3_BINDING_UNRESOLVED || result.via != AS3_SYNTAX_NONE)
            {
                return result;
            }
            if (scope && items[scope - 1].kind == AS3_NODE_PACKAGE && items[scope - 1].token_size)
            {
                const char *prefix = as3_bind_name(state, items[scope - 1].first_child);
                char *qualified = prefix ? as3_bind_join(state, prefix, strlen(prefix), name) : NULL;
                result = as3_bind_qualified(state, qualified, start);
                free(qualified);
                if (result.kind != AS3_BINDING_UNRESOLVED)
                {
                    return result;
                }
            }
        }
        if (!scope)
        {
            return ns ? result : as3_bind_qualified(state, name, start);
        }
    }
}


/* EN: Bind this or super to the nearest enclosing source class, if present.
 * RU: Связать this или super с ближайшим окружающим классом из исходника. */
static As3Binding receiver(const As3BindState *state, size_t scope)
{
    for (; scope; scope = state->sites[scope].outer)
    {
        if (state->program->syntax.items[scope - 1].kind == AS3_NODE_CLASS)
        {
            break;
        }
    }
    return as3_bind_result(AS3_BINDING_RECEIVER, scope ? scope - 1 : AS3_SYNTAX_NONE, AS3_SYNTAX_NONE);
}


/* EN: Resolve an explicitly namespaced simple name from the current scope.
 * RU: Разрешить простое имя с явным пространством имён из текущей области. */
static As3Binding qualified_namespace(As3BindState *state, const char *prefix, const char *name,
                                      size_t scope, int type_name)
{
    As3Binding ns = as3_bind_namespace(state, prefix, scope);
    if (ns.kind == AS3_BINDING_LOCAL || ns.kind == AS3_BINDING_CAPTURE)
    {
        return lexical(state, scope, ns.target + 1, name, type_name);
    }
    return missing();
}


/* EN: Resolve an expression name, including this, super and a static namespace selector.
 * RU: Разрешить имя в выражении, включая this, super и постоянный селектор пространства имён. */
static As3Binding expression_name(As3BindState *state, size_t index, size_t scope)
{
    const As3SyntaxNode *items = state->program->syntax.items;
    const As3SyntaxNode *node = &items[index];
    const char *name = as3_bind_name(state, index);
    if (!name)
    {
        return missing();
    }
    if (node->first_child != AS3_SYNTAX_NONE)
    {
        const As3SyntaxNode *selector = &items[node->first_child];
        const size_t part = selector->first_child;
        if (part != AS3_SYNTAX_NONE && items[part].kind == AS3_NODE_IDENTIFIER_PART &&
            items[part].next_sibling == AS3_SYNTAX_NONE && state->source[selector->begin] != '@')
        {
            return qualified_namespace(state, name, as3_bind_name(state, part), scope, 0);
        }
        return as3_bind_result(AS3_BINDING_DYNAMIC, AS3_SYNTAX_NONE, AS3_SYNTAX_NONE);
    }
    if (!strcmp(name, "this") || !strcmp(name, "super"))
    {
        return receiver(state, scope);
    }
    return lexical(state, scope, 0, name, 0);
}


/* EN: Bind a type, base or namespace initializer's qualified name.
 * RU: Связать полное имя типа, предка или инициализатора пространства имён. */
static As3Binding qualified_name(As3BindState *state, size_t index, size_t scope)
{
    const As3SyntaxNode *items = state->program->syntax.items;
    const As3SyntaxNode *node = &items[index];
    const As3SyntaxKind parent = items[node->parent].kind;
    if (parent == AS3_NODE_PACKAGE || parent == AS3_NODE_METADATA || parent == AS3_NODE_USE_NAMESPACE)
    {
        return as3_bind_result(AS3_BINDING_NONE, AS3_SYNTAX_NONE, AS3_SYNTAX_NONE);
    }
    const char *name = as3_bind_name(state, index);
    if (!name)
    {
        return missing();
    }
    if (parent == AS3_NODE_NAMESPACE)
    {
        return as3_bind_namespace(state, name, scope);
    }
    char *separator = strstr(state->sites[index + 1].name, "::");
    if (separator)
    {
        *separator = 0;
        As3Binding result = qualified_namespace(state, name, separator + 2, scope, 1);
        *separator = ':';
        return result;
    }
    return strchr(name, '.') ? as3_bind_qualified(state, name, scope) : lexical(state, scope, 0, name, 1);
}


/* EN/RU: See binding_internal.h. / См. binding_internal.h. */
void as3_bind_imports(As3BindState *state)
{
    const As3SyntaxTree *syntax = &state->program->syntax;
    for (size_t i = 0; i < syntax->count && !state->exhausted; ++i)
    {
        if (syntax->items[i].kind == AS3_NODE_IMPORT)
        {
            const char *name = as3_bind_name(state, i);
            if (name && !strchr(name, '*'))
            {
                store(state, i, as3_bind_qualified(state, name, state->sites[i + 1].outer));
            }
        }
    }
}


/* EN/RU: See binding_internal.h. / См. binding_internal.h. */
void as3_bind_references(As3BindState *state)
{
    const As3SyntaxTree *syntax = &state->program->syntax;
    for (size_t i = 0; i < syntax->count && !state->exhausted; ++i)
    {
        if (syntax->items[i].kind == AS3_NODE_USE_NAMESPACE)
        {
            const size_t qualifier = syntax->items[i].first_child;
            const char *name = as3_bind_name(state, qualifier);
            As3Binding result = as3_bind_namespace(state, name, state->sites[i + 1].outer);
            store(state, i, result);
            store(state, qualifier, result);
        }
    }
    for (size_t i = 0; i < syntax->count && !state->exhausted; ++i)
    {
        const As3SyntaxNode *node = &syntax->items[i];
        const size_t scope = state->sites[i + 1].outer;
        if (node->kind == AS3_NODE_NAME)
        {
            store(state, i, expression_name(state, i, scope));
        }
        else if (node->kind == AS3_NODE_QUALIFIED_NAME && node->parent != AS3_SYNTAX_NONE &&
                 syntax->items[node->parent].kind != AS3_NODE_USE_NAMESPACE)
        {
            store(state, i, qualified_name(state, i, scope));
        }
    }
}
