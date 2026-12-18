/* Copyright (c) 2026 bhgv
 * EN: Build source trees through actions in a checked Coco/R parse.
 * RU: Собрать деревья исходника через действия при проверке Coco/R.
 */
#include "declaration_actions.h"
#include <stdlib.h>

#define AS3_DECL_LIMIT 65536U       /* Preserve the declaration collector's node limit. */
#define AS3_SYNTAX_LIMIT 262144U    /* Bound syntax storage independently of parser work. */
#define AS3_INITIAL_CAPACITY 32U    /* First allocation in node records. */


/* EN: Temporary builder borrowed only during one serialized parse.
 * RU: Временный сборщик, заимствуемый во время одного последовательного разбора. */
typedef struct
{
    As3SyntaxTree result; /* Owned until the parse succeeds. */
    size_t capacity;      /* Allocated records in result. */
    size_t open;          /* Current open node index. */
    size_t closed;        /* Most recently closed node index. */
    size_t limit;         /* Node limit selected by the caller. */
    int exhausted;        /* Allocation or node budget failed. */
} Builder;

static Builder *active; /* Borrowed by grammar actions during one collection. */


/* EN: Append a child of the open node and begin recording kind at offset.
 * Return its index or AS3_SYNTAX_NONE when inactive or out of storage.
 * RU: Добавить потомка открытого узла и начать запись kind по offset.
 * Вернуть индекс или AS3_SYNTAX_NONE при отсутствии сбора или памяти. */
static size_t open_node(As3SyntaxKind kind, size_t offset)
{
    if (!active || active->exhausted)
    {
        return AS3_SYNTAX_NONE;
    }
    if (active->result.count == active->limit)
    {
        active->exhausted = 1;
        return AS3_SYNTAX_NONE;
    }
    if (active->result.count == active->capacity)
    {
        const size_t capacity = active->capacity ? active->capacity * 2 : AS3_INITIAL_CAPACITY;
        As3SyntaxNode *items = realloc(active->result.items, capacity * sizeof(*items));
        if (!items)
        {
            active->exhausted = 1;
            return AS3_SYNTAX_NONE;
        }
        active->result.items = items;
        active->capacity = capacity;
    }
    As3SyntaxNode *item = &active->result.items[active->result.count];
    *item = (As3SyntaxNode){kind, active->open, AS3_SYNTAX_NONE, AS3_SYNTAX_NONE, offset, offset, 0, 0};
    active->open = active->result.count++;
    return active->open;
}


/* EN: Get the latest open node when collection can still continue.
 * RU: Получить последний открытый узел, пока можно продолжать сбор. */
static As3SyntaxNode *current_node(void)
{
    if (!active || active->exhausted || active->open == AS3_SYNTAX_NONE)
    {
        return NULL;
    }
    return &active->result.items[active->open];
}


/* EN/RU: See declaration_actions.h. / См. declaration_actions.h. */
void as3_decl_open(As3DeclarationKind kind, long offset)
{
    open_node((As3SyntaxKind)kind, (size_t)offset);
}


/* EN/RU: See declaration_actions.h. / См. declaration_actions.h. */
void as3_decl_name(long offset)
{
    As3SyntaxNode *item = current_node();
    if (item)
    {
        item->token = (size_t)offset;
    }
}


/* EN/RU: See declaration_actions.h. / См. declaration_actions.h. */
void as3_decl_name_end(long end)
{
    As3SyntaxNode *item = current_node();
    if (item && end >= 0 && (size_t)end >= item->token)
    {
        item->token_size = (size_t)end - item->token;
    }
}


/* EN/RU: See declaration_actions.h. / См. declaration_actions.h. */
void as3_decl_close(long end)
{
    As3SyntaxNode *item = current_node();
    if (item)
    {
        item->end = (size_t)end;
        active->closed = active->open;
        active->open = item->parent;
    }
}


/* EN: Report whether the current parse collects the full syntax tree.
 * RU: Проверить, собирается ли полное дерево синтаксиса при текущем разборе. */
static int collecting_syntax(void)
{
    return active && active->limit == AS3_SYNTAX_LIMIT && !active->exhausted;
}


/* EN/RU: See declaration_actions.h. / См. declaration_actions.h. */
void as3_node_open(As3SyntaxKind kind, long offset)
{
    if (collecting_syntax())
    {
        open_node(kind, (size_t)offset);
    }
}


/* EN/RU: See declaration_actions.h. / См. declaration_actions.h. */
void as3_node_wrap(As3SyntaxKind kind, long offset, long length)
{
    if (!collecting_syntax())
    {
        return;
    }
    size_t left = active->closed;
    /* A recovered parse can reach an operator without a valid left operand. */
    const int has_left = left != AS3_SYNTAX_NONE && active->result.items[left].parent == active->open;
    const size_t begin = has_left ? active->result.items[left].begin : (size_t)offset;
    const size_t wrapped = open_node(kind, begin);
    if (wrapped != AS3_SYNTAX_NONE)
    {
        if (has_left)
        {
            active->result.items[left].parent = wrapped;
        }
        as3_node_token(offset, offset + length);
    }
}


/* EN/RU: See declaration_actions.h. / См. declaration_actions.h. */
void as3_node_token(long offset, long end)
{
    if (collecting_syntax())
    {
        as3_decl_name(offset);
        as3_decl_name_end(end);
    }
}


/* EN/RU: See declaration_actions.h. / См. declaration_actions.h. */
void as3_node_close(long end)
{
    if (collecting_syntax())
    {
        as3_decl_close(end);
    }
}


/* EN: Parse data and return an owned tree with the requested node limit.
 * On failure discard all nodes and set the optional diagnostic.
 * RU: Разобрать data и вернуть дерево с заданным пределом узлов.
 * При ошибке освободить все узлы и заполнить необязательную диагностику. */
static int collect(const void *data, size_t size, size_t limit, As3SyntaxTree *out, As3Diagnostic *diagnostic)
{
    Builder builder = {{NULL, 0, AS3_SYNTAX_NONE}, 0, AS3_SYNTAX_NONE, AS3_SYNTAX_NONE, limit, 0};
    *out = builder.result;
    active = &builder;
    const int accepted = as3_check(data, size, diagnostic);
    active = NULL;
    if (!accepted || builder.exhausted)
    {
        free(builder.result.items);
        if (accepted && diagnostic)
        {
            diagnostic->code = -5;
            snprintf(diagnostic->message, sizeof(diagnostic->message), "%s tree exceeds available storage",
                     limit == AS3_DECL_LIMIT ? "declaration" : "syntax");
        }
        return 0;
    }
    *out = builder.result;
    return 1;
}


/* EN/RU: See frontend.h. / См. frontend.h. */
int as3_collect_declarations(const void *data, size_t size, As3Declarations *out, As3Diagnostic *diagnostic)
{
    As3SyntaxTree tree;
    if (!out)
    {
        return 0;
    }
    *out = (As3Declarations){NULL, 0};
    if (!collect(data, size, AS3_DECL_LIMIT, &tree, diagnostic))
    {
        return 0;
    }
    if (tree.count)
    {
        out->items = malloc(tree.count * sizeof(*out->items));
        if (!out->items)
        {
            as3_syntax_free(&tree);
            if (diagnostic)
            {
                diagnostic->code = -5;
                snprintf(diagnostic->message, sizeof(diagnostic->message), "declaration tree exceeds available storage");
            }
            return 0;
        }
        for (size_t i = 0; i < tree.count; ++i)
        {
            const As3SyntaxNode *item = &tree.items[i];
            out->items[i] = (As3Declaration){(As3DeclarationKind)item->kind, item->parent, item->begin, item->end,
                                             item->token, item->token_size};
        }
        out->count = tree.count;
    }
    as3_syntax_free(&tree);
    return 1;
}


/* EN/RU: See frontend.h. / См. frontend.h. */
void as3_declarations_free(As3Declarations *declarations)
{
    if (declarations)
    {
        free(declarations->items);
        *declarations = (As3Declarations){0, 0};
    }
}


/* EN/RU: See frontend.h. / См. frontend.h. */
int as3_collect_syntax(const void *data, size_t size, As3SyntaxTree *out, As3Diagnostic *diagnostic)
{
    if (!out || !collect(data, size, AS3_SYNTAX_LIMIT, out, diagnostic))
    {
        return 0;
    }
    /* Sibling roots were created in source order, even when a parent wraps
     * an earlier operand. Prepending from the end preserves that order. */
    for (size_t i = out->count; i > 0; --i)
    {
        As3SyntaxNode *item = &out->items[i - 1];
        size_t *head = item->parent == AS3_SYNTAX_NONE ? &out->first_root : &out->items[item->parent].first_child;
        item->next_sibling = *head;
        *head = i - 1;
    }
    return 1;
}


/* EN/RU: See frontend.h. / См. frontend.h. */
void as3_syntax_free(As3SyntaxTree *tree)
{
    if (tree)
    {
        free(tree->items);
        *tree = (As3SyntaxTree){NULL, 0, AS3_SYNTAX_NONE};
    }
}
