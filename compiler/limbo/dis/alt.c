/* Copyright (c) 2026 bhgv
 * EN: Compile native blocking and nonblocking channel selections with rooted operands.
 * RU: Трансляция блокирующего и неблокирующего выбора каналов с учётом корней GC. */
#include "internal.h"

enum { GUARD_LIMIT = (RECORD_LIMIT - 2) / 2 }; /* Two header fields and two fields per guard. */

typedef struct
{
    Site arm;      /* Source body to execute for this result. */
    Value channel; /* Captured channel, owned until a guard wins. */
    Value payload; /* Typed, rooted storage for a send/receive. */
    Token name;    /* Optional inferred receive binding in the arm. */
    int send;      /* Send entries precede receives in the native table. */
    unsigned id;   /* Native result ordinal. */
} Guard;

typedef struct
{
    Guard guards[GUARD_LIMIT]; /* Guards in evaluation order. */
    Site fallback;            /* Wildcard arm, if present. */
    unsigned count;           /* Number of operations. */
    unsigned sends;           /* Number of send operations. */
} Alt;


/* EN: Evaluate a simple channel guard once, before entering the native wait.
 * RU: Вычислить простое условие канала один раз до входа в нативное ожидание. */
static void read_guard(Compiler *c, Guard *guard, Site label)
{
    Site assign = same_span(child(label), "Assignment");
    Site left = child(assign);
    Site right = next(left);
    Site receive;
    Value value;
    if (!assign.node.kind || next(child(label)).node.kind)
    {
        compiler_error(c, label, "alt guard requires a channel operation");
        return;
    }
    if (right.node.kind)
    {
        Cursor gap = between(left, right);
        Token op = read_token(&gap);
        if (token_is(op, "<-="))
        {
            guard->send = 1;
            guard->channel = expression(c, left);
        }
        else if (token_is(op, ":=") && same_span(left, "Primary").node.kind &&
            !child(same_span(left, "Primary")).node.kind && token_name(first_token(left)) &&
            !token_is(first_token(left), "nil"))
        {
            guard->name = first_token(left);
        }
        else
        {
            compiler_error(c, label, "alt receive binding requires one inferred name");
            return;
        }
    }
    if (!guard->send)
    {
        receive = same_span(right.node.kind ? right : left, "Unary");
        if (!token_is(first_token(receive), "<-"))
        {
            compiler_error(c, label, "alt guard requires a direct channel receive or send");
            return;
        }
        guard->channel = expression(c, child(receive));
    }
    if (!guard->channel.type || guard->channel.type->kind != T_CHAN)
    {
        compiler_error(c, label, "alt guard requires a typed channel");
        return;
    }
    guard->payload = temporary(c, guard->channel.type->element, label);
    if (guard->send)
    {
        value = expression(c, right);
        move(c, label, value, guard->payload);
    }
}


/* EN: Collect the selection's guards and its unique wildcard.
 * RU: Собрать условия выбора и единственную запасную ветвь. */
static void read_guards(Compiler *c, Site site, Alt *alt)
{
    Site arm;
    for (arm = child(site); arm.node.kind && !c->error[0]; arm = next(arm))
    {
        Site first = child(find_child(arm, "Qualifiers"));
        Site label;
        for (label = first; label.node.kind && !c->error[0]; label = next(label))
        {
            if (token_is(first_token(label), "*") && !child(label).node.kind)
            {
                if (alt->fallback.node.kind || next(first).node.kind)
                {
                    compiler_error(c, label, "alt wildcard must be unique and alone in its arm");
                }
                alt->fallback = arm;
            }
            else
            {
                Guard *guard;
                if (alt->count == GUARD_LIMIT)
                {
                    compiler_error(c, label, "too many alt guards");
                    return;
                }
                guard = &alt->guards[alt->count++];
                guard->arm = arm;
                read_guard(c, guard, label);
                alt->sends += guard->send;
            }
        }
    }
}


/* EN: Make an NC64 table of word counts and channel/operand-address pairs.
 * RU: Сформировать таблицу NC64: счётчики и пары из канала и адреса операнда. */
static Value guard_table(Compiler *c, Site site, Alt *alt)
{
    const Type *word = primitive(T_INT);
    Type *layout = new_type(c, site, T_TUPLE);
    Value table;
    unsigned index;
    unsigned send = 0;
    unsigned recv = alt->sends;
    Guard *ordered[GUARD_LIMIT];
    if (!layout)
    {
        return (Value){0};
    }
    add_field(c, layout, word, (Token){0}, site);
    add_field(c, layout, word, (Token){0}, site);
    for (index = 0; index < alt->count; index++)
    {
        Guard *guard = &alt->guards[index];
        guard->id = guard->send ? send++ : recv++;
        ordered[guard->id] = guard;
    }
    for (index = 0; index < alt->count; index++)
    {
        add_field(c, layout, ordered[index]->channel.type, (Token){0}, site);
        add_field(c, layout, word, (Token){0}, site);
    }
    table = temporary(c, layout, site);
    if (!table.type)
    {
        return table;
    }
    move(c, site, integer(c, site, alt->sends), field(table, 0));
    move(c, site, integer(c, site, alt->count - alt->sends), field(table, 1));
    for (index = 0; index < alt->count; index++)
    {
        Guard *guard = ordered[index];
        move(c, guard->arm, guard->channel, field(table, 2 + 2 * index));
        emit(c, guard->arm, LEA, guard->payload, operand(ABSENT, 0), field(table, 3 + 2 * index));
    }
    return table;
}


/* EN: Bind the winning receive and clear all guard roots before any transfer from its body.
 * RU: Связать выбранный результат и очистить корни условий до переходов из тела ветви. */
static int selected(Compiler *c, Guard guard, unsigned start, unsigned captured, int *exits)
{
    unsigned enclosing = enter_scope(c);
    int ends;
    if (guard.name.size)
    {
        Value binding = declare_local(c, guard.name, guard.arm, guard.payload.type);
        move(c, guard.arm, guard.payload, binding);
    }
    clear_temporaries(c, guard.arm, start, captured);
    ends = lower_block(c, find_child(guard.arm, "ArmBody"));
    leave_scope(c, guard.arm, enclosing, ends);
    if (!ends)
    {
        int branch = jump(c, guard.arm);
        patch(c, branch, *exits);
        *exits = branch;
    }
    return ends;
}


/* EN: Wait using the VM's channel rendezvous, then execute only the winning arm.
 * RU: Ожидать штатным механизмом каналов VM и выполнить только выбранную ветвь. */
int lower_alt(Compiler *c, Site site)
{
    Alt alt = {0};
    unsigned start = c->frame_generation;
    unsigned captured;
    unsigned index;
    Value table;
    Value choice;
    Loop control = {c->loop, -1, -1, 1, c->current->local_count};
    int exits = -1;
    int ends = 1;
    read_guards(c, site, &alt);
    if (c->error[0])
    {
        return 0;
    }
    table = guard_table(c, site, &alt);
    choice = temporary(c, primitive(T_INT), site);
    captured = c->frame_generation;
    emit(c, site, alt.fallback.node.kind ? NBALT : ALT, table, operand(ABSENT, 0), choice);
    c->loop = &control;
    for (index = 0; index < alt.count && !c->error[0]; index++)
    {
        Guard guard = alt.guards[index];
        int skip = compare(c, guard.arm, (Token){"!=", 2}, choice, integer(c, guard.arm, guard.id));
        ends &= selected(c, guard, start, captured, &exits);
        patch(c, skip, (int)c->code_count);
    }
    if (alt.fallback.node.kind && !c->error[0])
    {
        ends &= selected(c, (Guard){.arm = alt.fallback}, start, captured, &exits);
    }
    else if (!c->error[0])
    {
        static const char message[] = "\"invalid alt result\"";
        Value error = literal(c, site, (Token){message, sizeof(message) - 1});
        emit(c, site, RAISE, error, operand(ABSENT, 0), operand(ABSENT, 0));
    }
    c->loop = control.outer;
    retire_temporaries(c, start);
    patch_chain(c, exits, c->code_count);
    patch_chain(c, control.breaks, c->code_count);
    return ends && control.breaks < 0 && !c->error[0];
}
