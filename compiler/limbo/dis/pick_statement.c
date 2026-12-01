/* Copyright (c) 2026 bhgv
 * EN: Lower pick dispatch to checked native branches and narrowed lexical bindings.
 * RU: Трансляция pick в нативные переходы с уточнённым типом имени каждой ветви. */
#include "internal.h"

typedef struct
{
    Value value;                     /* Rooted snapshot of the selected reference. */
    Value tag;                       /* Captured integer tag read once. */
    Token name;                      /* Local binding introduced in each arm. */
    const Type *base;                 /* Tagged ADT with all candidate layouts. */
    unsigned char seen[RECORD_LIMIT]; /* Validation table for duplicate labels. */
    unsigned covered;                /* Count of tested tag values. */
    int exits;                       /* Pending jumps to the end of the pick. */
} PickDispatch;


/* EN: Add a deferred jump to one destination chain.
 * RU: Добавить отложенный переход в цепочку одной цели. */
static void chain(Compiler *c, int *tail, int branch)
{
    if (branch >= 0)
    {
        patch(c, branch, *tail);
        *tail = branch;
    }
}


/* EN: Compile a matched body using the safe concrete view of its captured reference.
 * RU: Транслировать выбранную ветвь с безопасным представлением конкретного варианта. */
static int arm_body(Compiler *c, PickDispatch *pick, Site arm, const Type *type)
{
    unsigned enclosing = enter_scope(c);
    Value binding = declare_local(c, pick->name, arm, type);
    Value narrowed = pick->value;
    int ends;
    narrowed.type = type;
    move(c, arm, narrowed, binding);
    release_value(c, arm, pick->value);
    ends = lower_block(c, find_child(arm, "ArmBody"));
    leave_scope(c, arm, enclosing, ends);
    if (!ends)
    {
        chain(c, &pick->exits, jump(c, arm));
    }
    return ends;
}


/* EN: Build one non-wildcard arm, checking that grouped tags share one layout.
 * RU: Сгенерировать ветвь по перечисленным тегам с проверкой общей раскладки. */
static int tagged_arm(Compiler *c, PickDispatch *pick, Site arm, Site tags)
{
    Cursor input = cursor(tags);
    const Type *variant = NULL;
    int matched = -1;
    int skip;
    int ends;
    do
    {
        Token tag = read_token(&input);
        int index = pick_index(pick->base, tag);
        const Type *layout;
        if (index < 0 || pick->seen[index])
        {
            compiler_error(c, tags, "unknown or repeated pick tag %.*s", (int)tag.size, tag.text);
            return 0;
        }
        layout = pick->base->tags[index].layout;
        if (variant && layout != variant)
        {
            compiler_error(c, tags, "pick arm mixes distinct variant layouts");
            return 0;
        }
        pick->seen[index] = 1;
        pick->covered++;
        variant = layout;
        chain(c, &matched, compare(c, tags, (Token){"==", 2}, pick->tag, integer(c, tags, index)));
    } while (token_is(read_token(&input), "or"));
    skip = jump(c, arm);
    patch_chain(c, matched, c->code_count);
    ends = arm_body(c, pick, arm, reference_type(c, variant, tags));
    patch(c, skip, (int)c->code_count);
    return ends;
}


/* EN: Dispatch captured tags once, with wildcard fallback and lexical arm cleanup.
 * RU: Выполнить один выбор по захваченному тегу с запасной ветвью и очисткой имён. */
int lower_pick(Compiler *c, Site site)
{
    PickDispatch pick = {0};
    Site input = child(site);
    Site fallback = {0};
    Site arm;
    Cursor prefix = cursor(site);
    unsigned start = c->frame_generation;
    unsigned first;
    Value source;
    Loop control = {c->loop, -1, -1, 1, c->current->local_count};
    int ends = 1;
    pick.value = temporary(c, primitive(T_NIL), input);
    pick.tag = temporary(c, primitive(T_INT), input);
    first = c->frame_generation;
    source = expression(c, input);
    if (!source.type || source.type->kind != T_REF)
    {
        compiler_error(c, site, "pick requires a reference to a tagged ADT");
        return 0;
    }
    pick.base = source.type->element;
    if (pick.base->parent)
    {
        pick.base = pick.base->parent;
    }
    if (!pick.base->tag_count)
    {
        compiler_error(c, site, "pick requires a reference to a tagged ADT");
        return 0;
    }
    read_token(&prefix); /* pick */
    pick.name = read_token(&prefix);
    pick.value.type = reference_type(c, pick.base, input);
    move(c, input, pick_tag_value(c, input, source), pick.tag);
    pick.exits = -1;
    move(c, input, source, pick.value);
    release_temporaries(c, input, first);

    c->loop = &control;
    for (arm = next(input); arm.node.kind && !c->error[0]; arm = next(arm))
    {
        Site tags = find_child(arm, "Tags");
        if (tags.node.kind)
        {
            ends &= tagged_arm(c, &pick, arm, tags);
        }
        else if (fallback.node.kind)
        {
            compiler_error(c, arm, "duplicate wildcard pick arm");
        }
        else
        {
            fallback = arm;
        }
    }
    if (fallback.node.kind && !c->error[0])
    {
        ends &= arm_body(c, &pick, fallback, pick.value.type);
    }
    else if (!c->error[0])
    {
        release_value(c, site, pick.value);
        if (pick.covered != pick.base->tag_count)
        {
            ends = 0;
        }
        else
        {
            /* Every real tag matched, so this instruction only catches invalid metadata. */
            static const char message[] = "\"invalid pick tag\"";
            Value error = literal(c, site, (Token){message, sizeof(message) - 1});
            emit(c, site, RAISE, error, operand(ABSENT, 0), operand(ABSENT, 0));
        }
    }
    c->loop = control.outer;
    patch_chain(c, pick.exits, c->code_count);
    patch_chain(c, control.breaks, c->code_count);
    retire_temporaries(c, start);
    return ends && control.breaks < 0 && !c->error[0];
}
