/* Copyright (c) 2026 bhgv
 * EN: Emit ordered strict comparisons and separate AS3 switch body entries.
 * RU: Выпускать строгие сравнения по порядку и отдельные входы в ветви switch AS3.
 */

/* EN/RU: See source_switch.h. / См. source_switch.h. */
void source_switch_begin(int selector)
{
    if (failed)
    {
        return;
    }
    if (switch_depth >= SOURCE_SWITCH_NESTING)
    {
        reject("switch nesting limit exceeded");
        return;
    }
    SourceSwitch *selection = &switches[switch_depth++];
    selection->id = ++switch_serial;
    selection->selector = selector;
    selection->loop_level = loop_depth;
    selection->clauses = 0;
    selection->default_clause = -1;
    selection->breaks = 0;
}


/* EN/RU: See source_switch.h. / См. source_switch.h. */
void source_switch_label(int is_default)
{
    if (failed)
    {
        return;
    }
    SourceSwitch *selection = &switches[switch_depth - 1];
    if (is_default && selection->default_clause >= 0)
    {
        reject("duplicate default clause in AS3 switch");
        return;
    }
    const int clause = selection->clauses++;
    const int id = selection->id;
    if (is_default)
    {
        selection->default_clause = clause;
    }
    if (blocks_used > FIR_BLOCKS - 2)
    {
        reject("switch clause block limit exceeded");
        return;
    }
    blocks_used += 2;
    if (!clause)
    {
        source_promote_locals(1);
        source_enter_scope();
        if (failed)
        {
            return;
        }
        fprintf(destination, "    jump ^switch%d_test0\n", id);
    }
    else if (!path_closed)
    {
        /* Dispatch tests are skipped on fallthrough. */
        fprintf(destination, "    jump ^switch%d_body%d\n", id, clause);
    }
    fprintf(destination, "^switch%d_test%d:\n", id, clause);
    path_closed = 0;
}


/* EN/RU: See source_switch.h. / См. source_switch.h. */
void source_switch_body(int match)
{
    if (failed)
    {
        return;
    }
    const SourceSwitch *selection = &switches[switch_depth - 1];
    const int id = selection->id;
    const int clause = selection->clauses - 1;
    if (match >= 0)
    {
        const int condition = table_operation(T_BOOL, "as.strict_eq", selection->selector, match);
        if (failed)
        {
            return;
        }
        fprintf(destination, "    if %%v%d, ^switch%d_body%d, ^switch%d_test%d\n",
            condition, id, clause, id, clause + 1);
    }
    else
    {
        fprintf(destination, "    jump ^switch%d_test%d\n", id, clause + 1);
    }
    fprintf(destination, "^switch%d_body%d:\n", id, clause);
}


/* EN: Close a break path if the innermost transfer target is an AS3 switch.
 * Return false when a loop has priority or no switch is active.
 * RU: Закрыть ветвь break, если ближайшая цель — switch AS3.
 * Вернуть false, если ближе цикл или активного switch нет. */
static int source_switch_break(void)
{
    if (!switch_depth || switches[switch_depth - 1].loop_level != loop_depth)
    {
        return 0;
    }
    SourceSwitch *selection = &switches[switch_depth - 1];
    if (source_cleanup_transfer(CleanupBreak, -1, 1))
    {
        return 1;
    }
    fprintf(destination, "    jump ^switch%d_end\n", selection->id);
    source_debug_event("break", -1, "", debug_scopes[scope_depth], scope_depth, location);
    selection->breaks = 1;
    path_closed = 1;
    return 1;
}


/* EN/RU: See source_switch.h. / См. source_switch.h. */
void source_switch_end(void)
{
    if (failed)
    {
        return;
    }
    const SourceSwitch *selection = &switches[--switch_depth];
    if (!selection->clauses)
    {
        return;
    }
    source_leave_scope();
    const int has_default = selection->default_clause >= 0;
    const int exit_reached = !has_default || !path_closed || selection->breaks;
    const int blocks = 1 + exit_reached;
    if (blocks_used > FIR_BLOCKS - blocks)
    {
        reject("switch exit block limit exceeded");
        return;
    }
    blocks_used += blocks;
    const int id = selection->id;
    if (!path_closed)
    {
        fprintf(destination, "    jump ^switch%d_end\n", id);
    }
    fprintf(destination, "^switch%d_test%d:\n", id, selection->clauses);
    if (has_default)
    {
        fprintf(destination, "    jump ^switch%d_body%d\n", id, selection->default_clause);
    }
    else
    {
        fprintf(destination, "    jump ^switch%d_end\n", id);
    }
    if (exit_reached)
    {
        fprintf(destination, "^switch%d_end:\n", id);
    }
    path_closed = !exit_reached;
}
