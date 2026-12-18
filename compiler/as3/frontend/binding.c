/* Copyright (c) 2026 bhgv
 * EN: Discover AS3 scopes, index definitions and publish their binding results.
 * RU: Найти области AS3, проиндексировать определения и опубликовать привязки.
 */
#include "binding_internal.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>


/* EN: Return the bucket for a name, lexical scope and namespace.
 * RU: Получить хеш-корзину для имени, области видимости и пространства имён. */
static size_t bucket(const As3BindState *state, size_t scope, size_t ns, const char *name)
{
    uint32_t hash = UINT32_C(2166136261);
    for (const unsigned char *ch = (const unsigned char *)name; *ch; ++ch)
    {
        hash = (hash ^ *ch) * UINT32_C(16777619);
    }
    return (hash ^ (scope * 131U) ^ (ns * 257U)) & (state->bucket_count - 1);
}


/* EN/RU: See binding_internal.h. / См. binding_internal.h. */
As3Binding as3_bind_result(As3BindingKind kind, size_t target, size_t via)
{
    return (As3Binding){kind, AS3_SYNTAX_NONE, target, via};
}


/* EN/RU: See binding_internal.h. / См. binding_internal.h. */
As3Binding as3_bind_lookup(const As3BindState *state, size_t scope, size_t ns, const char *name, size_t as_scope)
{
    const As3SyntaxNode *items = state->program->syntax.items;
    const size_t head = bucket(state, scope, ns, name);
    size_t target = AS3_SYNTAX_NONE;
    for (size_t i = state->heads[head]; i; i = state->symbols[i].next)
    {
        const As3BindSymbol *symbol = &state->symbols[i];
        if (scope != symbol->scope || ns != symbol->ns || strcmp(name, symbol->name))
        {
            continue;
        }
        if (target != AS3_SYNTAX_NONE && target != symbol->target &&
            (items[target].kind != AS3_NODE_VARIABLE || items[symbol->target].kind != AS3_NODE_VARIABLE))
        {
            return as3_bind_result(AS3_BINDING_AMBIGUOUS, AS3_SYNTAX_NONE, AS3_SYNTAX_NONE);
        }
        if (target == AS3_SYNTAX_NONE || items[symbol->target].begin < items[target].begin)
        {
            target = symbol->target;
        }
    }
    const size_t via = ns ? ns - 1 : AS3_SYNTAX_NONE;
    if (target == AS3_SYNTAX_NONE)
    {
        return as3_bind_result(AS3_BINDING_UNRESOLVED, target, via);
    }
    const size_t owner = scope <= state->program->syntax.count ? state->sites[scope].callable : 0;
    const As3BindingKind kind = owner && owner != state->sites[as_scope].callable ?
                                AS3_BINDING_CAPTURE : AS3_BINDING_LOCAL;
    return as3_bind_result(kind, target, via);
}


/* EN: Add a symbol under scope and ns. Take ownership of alias when supplied.
 * RU: Добавить символ в область scope и пространство ns, принять владение alias. */
static void define_symbol(As3BindState *state, size_t scope, size_t ns, const char *name, char *alias, size_t target)
{
    const size_t slot = bucket(state, scope, ns, name);
    const size_t symbol = ++state->symbol_count;
    state->symbols[symbol] = (As3BindSymbol){name, alias, scope, ns, target, state->heads[slot]};
    state->heads[slot] = symbol;
}


/* EN: Indicate whether kind introduces a function or task scope.
 * RU: Определить, вводит ли вид узла область функции или задачи. */
static int callable_kind(As3SyntaxKind kind)
{
    return kind == AS3_NODE_FUNCTION || kind == AS3_NODE_CLOSURE || kind == AS3_NODE_ASINC || kind == AS3_NODE_TASK;
}


/* EN: Classify kind as a scope for hoisted declarations, a lexical boundary or neither.
 * RU: Определить, вводит ли узел область переменных, лексическую границу или ни одну из них. */
static void enter_scope(As3BindSite *site, const As3BindSite *parent, size_t id, As3SyntaxKind kind)
{
    site->outer = parent->scope;
    site->hoist = parent->hoist;
    site->callable = parent->callable;
    site->scope = site->outer;
    if (callable_kind(kind))
    {
        site->scope = id;
        site->hoist = id;
        site->callable = id;
    }
    else if (kind == AS3_NODE_PACKAGE || kind == AS3_NODE_CLASS || kind == AS3_NODE_INTERFACE)
    {
        site->scope = id;
        site->hoist = id;
    }
    else if (kind == AS3_NODE_BLOCK || kind == AS3_NODE_CATCH || kind == AS3_NODE_WITH)
    {
        site->scope = id;
    }
}


/* EN: Identify a grammar built-in modifier, leaving custom namespace modifiers to lookup.
 * RU: Определить встроенный модификатор грамматики, чтобы искать пользовательские пространства отдельно. */
static int builtin_modifier(const char *name)
{
    return !strcmp(name, "public") || !strcmp(name, "private") || !strcmp(name, "protected") ||
           !strcmp(name, "internal") || !strcmp(name, "static") || !strcmp(name, "final") ||
           !strcmp(name, "override") || !strcmp(name, "dynamic");
}


/* EN: Attach a custom modifier to its next declaration within a sibling list.
 * RU: Связать пользовательский модификатор со следующей декларацией среди соседей. */
static void record_modifiers(As3BindState *state, size_t node)
{
    const As3SyntaxNode *items = state->program->syntax.items;
    size_t modifier = 0;
    while (node != AS3_SYNTAX_NONE && !state->exhausted)
    {
        const As3SyntaxKind kind = items[node].kind;
        if (kind == AS3_NODE_MODIFIER)
        {
            const char *name = as3_bind_name(state, node);
            if (name && !builtin_modifier(name))
            {
                modifier = node + 1;
            }
        }
        else if (kind != AS3_NODE_METADATA)
        {
            state->sites[node + 1].modifier = modifier;
            modifier = 0;
        }
        node = items[node].next_sibling;
    }
}


/* EN: Walk the tree in source order so each site's inherited state is available.
 * RU: Обойти дерево в порядке исходника, чтобы состояние предков было доступно. */
static void discover_scopes(As3BindState *state)
{
    As3SyntaxTree *syntax = &state->program->syntax;
    const As3SyntaxNode *items = syntax->items;
    record_modifiers(state, syntax->first_root);
    size_t i = syntax->first_root;
    while (i != AS3_SYNTAX_NONE && !state->exhausted)
    {
        const As3SyntaxNode *node = &items[i];
        size_t enclosing = node->parent == AS3_SYNTAX_NONE ? 0 : node->parent + 1;
        if (enclosing && items[enclosing - 1].kind == AS3_NODE_WITH && items[enclosing - 1].first_child == i)
        {
            enclosing = state->sites[enclosing].outer;
        }
        As3BindSite *site = &state->sites[i + 1];
        enter_scope(site, &state->sites[enclosing], i + 1, node->kind);
        state->program->bindings[i] = as3_bind_result(AS3_BINDING_NONE, AS3_SYNTAX_NONE, AS3_SYNTAX_NONE);
        state->program->bindings[i].scope = site->outer ? site->outer - 1 : AS3_SYNTAX_NONE;
        As3BindSite *scope = &state->sites[site->outer];
        if (node->kind == AS3_NODE_IMPORT || node->kind == AS3_NODE_USE_NAMESPACE)
        {
            size_t *head = node->kind == AS3_NODE_IMPORT ? &scope->imports : &scope->uses;
            site->next = *head;
            *head = i + 1;
        }
        if (node->first_child != AS3_SYNTAX_NONE)
        {
            record_modifiers(state, node->first_child);
            i = node->first_child;
        }
        else
        {
            while (i != AS3_SYNTAX_NONE && items[i].next_sibling == AS3_SYNTAX_NONE)
            {
                i = items[i].parent;
            }
            if (i != AS3_SYNTAX_NONE)
            {
                i = items[i].next_sibling;
            }
        }
    }
}


/* EN: Select the scope that owns the declaration at index.
 * RU: Выбрать область, владеющую декларацией с индексом index. */
static size_t declaration_owner(const As3BindState *state, size_t index)
{
    const As3SyntaxKind kind = state->program->syntax.items[index].kind;
    const As3BindSite *site = &state->sites[index + 1];
    if (kind == AS3_NODE_CATCH || kind == AS3_NODE_CLOSURE || kind == AS3_NODE_TASK)
    {
        return site->scope;
    }
    if (kind == AS3_NODE_NAMESPACE)
    {
        return site->outer;
    }
    return state->sites[site->outer].hoist;
}


/* EN: Register an unqualified declaration and its package alias, if present.
 * RU: Зарегистрировать объявленное имя и его полное имя пакета при наличии. */
static void index_definition(As3BindState *state, size_t index, size_t ns)
{
    const char *name = as3_bind_name(state, index);
    if (!name)
    {
        return;
    }
    const As3SyntaxTree *syntax = &state->program->syntax;
    const size_t scope = declaration_owner(state, index);
    define_symbol(state, scope, ns, name, NULL, index);
    As3Binding *binding = &state->program->bindings[index];
    binding->kind = AS3_BINDING_DECLARED;
    binding->target = index;
    binding->via = ns ? ns - 1 : AS3_SYNTAX_NONE;
    if (!ns && scope && syntax->items[scope - 1].kind == AS3_NODE_PACKAGE)
    {
        const As3SyntaxNode *package = &syntax->items[scope - 1];
        const char *prefix = package->token_size ? as3_bind_name(state, package->first_child) : "";
        char *alias = prefix ? as3_bind_join(state, prefix, strlen(prefix), name) : NULL;
        if (alias)
        {
            define_symbol(state, syntax->count + 1, 0, alias, alias, index);
        }
    }
}


/* EN: Test whether this syntax kind introduces a name.
 * RU: Определить, вводит ли данный вид синтаксиса имя. */
static int declaration_kind(As3SyntaxKind kind)
{
    return callable_kind(kind) || kind == AS3_NODE_VARIABLE || kind == AS3_NODE_CLASS ||
           kind == AS3_NODE_INTERFACE || kind == AS3_NODE_NAMESPACE || kind == AS3_NODE_CATCH ||
           kind == AS3_NODE_PARAMETER || kind == AS3_NODE_REST_PARAMETER;
}


/* EN: Index ordinary declarations first so custom modifiers can find their namespace.
 * RU: Сначала проиндексировать обычные декларации для поиска пространства модификатора. */
static void index_declarations(As3BindState *state)
{
    const As3SyntaxTree *syntax = &state->program->syntax;
    for (size_t i = 0; i < syntax->count && !state->exhausted; ++i)
    {
        const As3SyntaxNode *node = &syntax->items[i];
        if (!declaration_kind(node->kind) || !node->token_size)
        {
            continue;
        }
        As3BindSite *site = &state->sites[i + 1];
        if (node->kind == AS3_NODE_VARIABLE && node->parent != AS3_SYNTAX_NONE)
        {
            site->modifier = state->sites[node->parent + 1].modifier;
        }
        if (!site->modifier)
        {
            index_definition(state, i, 0);
        }
    }
    as3_bind_imports(state);
    for (size_t i = 0; i < syntax->count && !state->exhausted; ++i)
    {
        const As3SyntaxNode *node = &syntax->items[i];
        const As3BindSite *site = &state->sites[i + 1];
        if (!declaration_kind(node->kind) || !node->token_size || !site->modifier)
        {
            continue;
        }
        const char *name = as3_bind_name(state, site->modifier - 1);
        if (name)
        {
            As3Binding result = as3_bind_namespace(state, name, site->outer);
            result.scope = state->program->bindings[site->modifier - 1].scope;
            state->program->bindings[site->modifier - 1] = result;
            if (result.kind == AS3_BINDING_LOCAL || result.kind == AS3_BINDING_CAPTURE)
            {
                index_definition(state, i, result.target + 1);
            }
            else
            {
                state->program->bindings[i].kind = AS3_BINDING_UNRESOLVED;
                state->program->bindings[i].via = site->modifier - 1;
            }
        }
    }
}


/* EN: Release temporary sites and index entries, keeping only public binding data.
 * RU: Освободить рабочие записи областей и индекс, сохранив открытые данные привязки. */
static void free_index(As3BindState *state)
{
    if (state->sites)
    {
        for (size_t i = 1; i <= state->program->syntax.count; ++i)
        {
            free(state->sites[i].name);
        }
    }
    for (size_t i = 1; i <= state->symbol_count; ++i)
    {
        free(state->symbols[i].alias);
    }
    free(state->sites);
    free(state->symbols);
    free(state->heads);
}


/* EN/RU: See frontend.h. / См. frontend.h. */
int as3_bind_program(const void *data, size_t size, const As3BindingOptions *options,
                     As3Program *out, As3Diagnostic *diagnostic)
{
    if (!out)
    {
        return 0;
    }
    *out = (As3Program){0};
    if (!as3_collect_syntax(data, size, &out->syntax, diagnostic))
    {
        return 0;
    }
    const size_t count = out->syntax.count;
    if (!count)
    {
        return 1;
    }
    As3BindState state = {0};
    state.source = data;
    state.options = options;
    state.program = out;
    state.bucket_count = 32;
    while (state.bucket_count < count * 2)
    {
        state.bucket_count *= 2;
    }
    state.sites = calloc(count + 1, sizeof(*state.sites));
    state.symbols = malloc((count * 2 + 1) * sizeof(*state.symbols));
    state.heads = calloc(state.bucket_count, sizeof(*state.heads));
    out->bindings = malloc(count * sizeof(*out->bindings));
    if (state.sites && state.symbols && state.heads && out->bindings)
    {
        discover_scopes(&state);
        index_declarations(&state);
        as3_bind_references(&state);
    }
    else
    {
        state.exhausted = 1;
    }
    free_index(&state);
    if (state.exhausted)
    {
        as3_program_free(out);
        if (diagnostic)
        {
            diagnostic->code = -5;
            snprintf(diagnostic->message, sizeof(diagnostic->message), "AS3 name binding exceeds available storage");
        }
        return 0;
    }
    return 1;
}


/* EN/RU: See frontend.h. / См. frontend.h. */
void as3_program_free(As3Program *program)
{
    if (program)
    {
        as3_syntax_free(&program->syntax);
        free(program->bindings);
        program->bindings = NULL;
    }
}
