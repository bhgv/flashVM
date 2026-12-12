/* Copyright (c) 2026 bhgv
 * EN: Record declaration ranges during a checked Coco/R parse and publish them as one tree.
 * RU: Записать диапазоны деклараций при проверке Coco/R и опубликовать единое дерево.
 */
#include "declaration_actions.h"
#include <stdlib.h>

#define AS3_DECL_LIMIT 65536U /* Bound the tree independently of the parser's token budget. */
#define AS3_DECL_INITIAL_CAPACITY 32U /* First allocation in declaration records. */


/* EN: Temporary builder borrowed only during one serialized parse.
 * RU: Временный сборщик, заимствуемый во время одного последовательного разбора. */
typedef struct
{
    As3Declarations result; /* Owned until the parse succeeds. */
    size_t capacity;       /* Allocated records in result. */
    size_t open;           /* Latest open declaration. */
    int exhausted;        /* Allocation or range budget failed. */
} Builder;

static Builder *active; /* Borrowed by grammar actions during declaration collection. */


/* EN/RU: See declaration_actions.h. / См. declaration_actions.h. */
void as3_decl_open(As3DeclarationKind kind, long offset)
{
    if (!active || active->exhausted)
    {
        return;
    }
    if (active->result.count == AS3_DECL_LIMIT)
    {
        active->exhausted = 1;
        return;
    }
    if (active->result.count == active->capacity)
    {
        const size_t capacity = active->capacity ? active->capacity * 2 : AS3_DECL_INITIAL_CAPACITY;
        As3Declaration *items = realloc(active->result.items, capacity * sizeof(*items));
        if (!items)
        {
            active->exhausted = 1;
            return;
        }
        active->result.items = items;
        active->capacity = capacity;
    }
    As3Declaration *item = &active->result.items[active->result.count];
    *item = (As3Declaration){kind, active->open, (size_t)offset, (size_t)offset, 0, 0};
    active->open = active->result.count++;
}


/* EN/RU: See declaration_actions.h. / См. declaration_actions.h. */
void as3_decl_name(long offset)
{
    if (active && !active->exhausted && active->open != AS3_DECL_NO_PARENT)
    {
        active->result.items[active->open].name = (size_t)offset;
    }
}


/* EN/RU: See declaration_actions.h. / См. declaration_actions.h. */
void as3_decl_name_end(long end)
{
    if (active && !active->exhausted && active->open != AS3_DECL_NO_PARENT)
    {
        As3Declaration *item = &active->result.items[active->open];
        if (end >= 0 && (size_t)end >= item->name)
        {
            item->name_size = (size_t)end - item->name;
        }
    }
}


/* EN/RU: See declaration_actions.h. / См. declaration_actions.h. */
void as3_decl_close(long end)
{
    if (active && !active->exhausted && active->open != AS3_DECL_NO_PARENT)
    {
        As3Declaration *item = &active->result.items[active->open];
        item->end = (size_t)end;
        active->open = item->parent;
    }
}


/* EN/RU: See frontend.h. / См. frontend.h. */
int as3_collect_declarations(const void *data, size_t size, As3Declarations *out, As3Diagnostic *diagnostic)
{
    if (!out)
    {
        return 0;
    }
    Builder builder = {{0, 0}, 0, AS3_DECL_NO_PARENT, 0};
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
            snprintf(diagnostic->message, sizeof(diagnostic->message), "declaration tree exceeds available storage");
        }
        return 0;
    }
    *out = builder.result;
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
