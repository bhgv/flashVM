/* Copyright (c) 2026 bhgv
 * EN: Lower scalar case selections, grouped labels and inclusive constant ranges.
 * RU: Трансляция case для скаляров, групп меток и включительных диапазонов. */
#include "internal.h"

enum { CASE_LABEL_LIMIT = 256 }; /* Bound compile-time overlap checks. */

typedef struct
{
    Value low;  /* Inclusive lower constant. */
    Value high; /* Inclusive upper constant. */
} CaseRange;


/* EN: Validate a range against the selector and all earlier labels.
 * RU: Проверить диапазон по типу селектора и всем предыдущим меткам. */
static int label_range(Compiler *c, Site label, Value selector, CaseRange *ranges, unsigned *count)
{
    Site first = child(label);
    Site last = next(first);
    CaseRange range;
    unsigned index;
    if (*count == CASE_LABEL_LIMIT)
    {
        compiler_error(c, label, "too many case labels");
        return 0;
    }
    range.low = evaluate_constant(c, first);
    range.high = last.node.kind ? evaluate_constant(c, last) : range.low;
    if (range.low.type != selector.type || range.high.type != selector.type ||
        constant_order(c, range.low, range.high) > 0)
    {
        compiler_error(c, label, "invalid case label type or reversed range");
        return 0;
    }
    for (index = 0; index < *count; index++)
    {
        if (constant_order(c, range.low, ranges[index].high) <= 0 &&
            constant_order(c, ranges[index].low, range.high) <= 0)
        {
            compiler_error(c, label, "overlapping case labels");
            return 0;
        }
    }
    ranges[(*count)++] = range;
    return 1;
}


/* EN: Chain a matching branch using one or two typed comparisons.
 * RU: Добавить переход при совпадении через одно или два сравнения по типу. */
static int match_label(Compiler *c, Site site, Value selector, CaseRange range, int chain)
{
    int match;
    if (constant_order(c, range.low, range.high) == 0)
    {
        match = compare(c, site, (Token){"==", 2}, selector, range.low);
    }
    else
    {
        int below = compare(c, site, (Token){"<", 1}, selector, range.low);
        match = compare(c, site, (Token){"<=", 2}, selector, range.high);
        patch(c, below, (int)c->code_count);
    }
    patch(c, match, chain);
    return match;
}


/* EN: Lower a selected body with no fallthrough and clear the dispatch owner.
 * RU: Транслировать выбранную ветвь без проваливания, освободив селектор. */
static int arm_body(Compiler *c, Site arm, Value selector, int *exits)
{
    unsigned enclosing = enter_scope(c);
    int ends;
    release_value(c, arm, selector);
    ends = lower_block(c, find_child(arm, "ArmBody"));
    leave_scope(c, arm, enclosing, ends);
    if (!ends)
    {
        int branch = jump(c, arm);
        patch(c, branch, *exits);
        *exits = branch;
    }
    return ends;
}


/* EN: Evaluate the selector once and emit case dispatch and lexical transfers.
 * RU: Вычислить селектор один раз и сгенерировать выбор и лексические переходы. */
int lower_case(Compiler *c, Site site)
{
    Site input = child(site);
    Site fallback = {0};
    Site arm;
    CaseRange ranges[CASE_LABEL_LIMIT];
    unsigned count = 0;
    const unsigned start = c->frame_generation;
    Value selector = expression(c, input);
    Loop control = {c->loop, -1, -1, 1, c->current->local_count};
    int exits = -1;
    int ends = 1;
    if (selector.type != primitive(T_INT) && selector.type != primitive(T_BIG) &&
        selector.type != primitive(T_STRING))
    {
        compiler_error(c, input, "case selector must be int, big or string");
        return 0;
    }
    {
        unsigned evaluated = c->frame_generation;
        selector = snapshot(c, input, selector);
        release_temporary_range(c, input, start, evaluated);
    }
    c->loop = &control;
    for (arm = next(input); arm.node.kind && !c->error[0]; arm = next(arm))
    {
        Site labels = find_child(arm, "Qualifiers");
        Site label = child(labels);
        int matched = -1;
        int skip;
        if (!child(label).node.kind && token_is(first_token(label), "*"))
        {
            if (next(label).node.kind || fallback.node.kind)
            {
                compiler_error(c, labels, "case wildcard must be unique and alone in its arm");
                break;
            }
            fallback = arm;
            continue;
        }
        for (; label.node.kind && !c->error[0]; label = next(label))
        {
            if (!label_range(c, label, selector, ranges, &count))
            {
                break;
            }
            matched = match_label(c, label, selector, ranges[count - 1], matched);
        }
        if (c->error[0])
        {
            break;
        }
        skip = jump(c, arm);
        patch_chain(c, matched, c->code_count);
        ends &= arm_body(c, arm, selector, &exits);
        patch(c, skip, (int)c->code_count);
    }
    if (fallback.node.kind && !c->error[0])
    {
        ends &= arm_body(c, fallback, selector, &exits);
    }
    else
    {
        release_value(c, site, selector);
        ends = 0;
    }
    c->loop = control.outer;
    patch_chain(c, exits, c->code_count);
    patch_chain(c, control.breaks, c->code_count);
    retire_temporaries(c, start);
    return ends && control.breaks < 0 && !c->error[0];
}
