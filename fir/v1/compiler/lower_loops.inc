/* Copyright (c) 2026 bhgv
 * EN: Stage while, do and collection loops and transfers.
 * RU: Подготавливать while, do, обходы коллекций и переходы.
 */

/* Begin a while continuation before parsing its condition. Reserve typed cells
 * for all active declarations, including unreadable zero/nil storage. Body writes
 * then dominate later reads within that iteration without exporting exit facts.
 * Return the unique loop ID. Sticky limits prevent publication;
 * no runtime storage is allocated by this compiler function. */
static int source_loop_open(void)
{
    int loop = ++loop_serial;
    if (loop_depth >= 64 || blocks_used + 3 > FIR_BLOCKS)
    {
        reject("loop nesting/block limit exceeded");
        return loop;
    }
    source_promote_locals(1);
    loop_id[loop_depth] = loop;
    loop_for_context[loop_depth] = -1;
    loop_iteration[loop_depth] = loop_continues[loop_depth] = 0;
    {
        int name;
        for (name = 0; name < name_count; name++)
        {
            loop_initialized[loop_depth][name] = bindings[name] >= 0;
            loop_entry_cells[loop_depth][name] = table_cells[name];
        }
    }
    loop_names[loop_depth++] = name_count;
    path_closed = 0;
    blocks_used += 3;
    return loop;
}


/* EN: Open the loop and enter its test before the body.
 * RU: Открыть цикл и начать с условия перед телом. */
int source_loop_begin(void)
{
    const int loop = source_loop_open();
    if (!failed)
    {
        fprintf(destination, "    jump ^loop%d_test\n^loop%d_test:\n", loop, loop);
        source_debug_event("while-test", -1, "", debug_scopes[scope_depth], scope_depth, location);
    }
    return loop;
}


/* Branch from a while test to its statement body or continuation. loop is the
 * parser-owned ID; condition is a checked bool/inversion pair. No bindings are
 * merged: loop-carried values reside in their dominating scalar cells. */
void source_loop_condition(int loop, SourceCondition condition)
{
    if (!failed)
    {
        fprintf(destination,
                "    if %%v%d, ^loop%d_%s, ^loop%d_%s\n^loop%d_body:\n",
                condition.value,
                loop,
                condition.invert ? "end" : "body",
                loop,
                condition.invert ? "body" : "end",
                loop);
        source_debug_event("while-branch", condition.value, "", debug_scopes[scope_depth], scope_depth, location);
    }
}


/* EN/RU: See source_enumeration.h. / См. source_enumeration.h. */
void source_abc_enum_declare(int name, const FirAbcType *type)
{
    const FirAbcType any = {T_ANY, ""};
    const int value = table_operation(T_ANY, "abc.nullish \"undefined\"", -1, -1);
    source_abc_typed_binding(name, value, 0, type->kind == T_VOID ? &any : type);
}


/* EN/RU: See source_enumeration.h. / См. source_enumeration.h. */
int source_abc_enum_begin(int receiver, int name, int each)
{
    const int start = table_operation(T_I32, "const.i32 0", -1, -1);
    const int object = table_operation(T_AS_SLOT, "as.local", receiver, -1);
    const int index = table_operation(T_AS_SLOT, "as.local", start, -1);
    const int loop = source_loop_begin();
    fir_source_statement_line(location.line);
    const SourceCondition condition = {table_operation(T_BOOL, "abc.hasnext2", object, index), 0};
    source_loop_condition(loop, condition);
    const int item = table_operation(T_ANY, each ? "abc.nextvalue" : "abc.nextname", object, index);
    source_assign(name, item, 0);
    return loop;
}


/* Retire one loop's compiler context without promoting body-only initialization.
 * No arguments or runtime work. Restore uninitialized entry bindings and their
 * dominating cell IDs; a potentially empty body cannot export a new cell/value. */
static void source_loop_leave(void)
{
    if (loop_depth)
    {
        int name;
        int depth = --loop_depth;
        for (name = 0; name < loop_names[depth]; name++)
        {
            if (!loop_initialized[depth][name])
            {
                bindings[name] = -1;
                table_cells[name] = loop_entry_cells[depth][name];
            }
        }
    }
}


/* Close a while body after its lexical locals have retired. Emit the backedge
 * and continuation for loop, then pop one parser loop context. No native mutex
 * spans the backedge unless explicit FIR ownership has been balanced there. */
void source_loop_end(int loop)
{
    if (!failed)
    {
        if (!path_closed)
        {
            fprintf(destination, "    jump ^loop%d_test\n", loop);
        }
        fprintf(destination, "^loop%d_end:\n", loop);
        source_debug_event("while-end", -1, "", debug_scopes[scope_depth], scope_depth, location);
    }
    source_loop_leave();
    path_closed = 0;
}


/* EN: Enter the first body before testing a post-test loop.
 * RU: Войти в тело цикла до первой проверки условия. */
int source_do_begin(void)
{
    const int loop = source_loop_open();
    if (!failed)
    {
        fprintf(destination, "    jump ^loop%d_body\n^loop%d_body:\n", loop, loop);
        source_debug_event("do-body", -1, "", debug_scopes[scope_depth], scope_depth, location);
    }
    return loop;
}


/* EN: Reserve a private stream and record its current output parent.
 * RU: Зарезервировать закрытый поток и запомнить текущий поток вывода. */
static int source_stage_loop_output(void)
{
    int context;
    for (context = 0; context < 64 && for_contexts[context].step; context++)
    {
    }
    if (context == 64)
    {
        reject("staged loop output context limit exceeded");
        return -1;
    }
    for_contexts[context].parent = destination;
    for_contexts[context].step = fir_temporary();
    if (!for_contexts[context].step)
    {
        reject("cannot allocate staged loop output");
        return -1;
    }
    return context;
}


/* EN: Open the loop test, which also receives continue. If every body path
 * breaks, parse and type-check the condition in a discard stream.
 * RU: Открыть проверку условия, куда переходит continue. Если все пути в теле
 * завершаются break, разобрать и проверить тип условия в черновом потоке. */
int source_do_test(int loop)
{
    if (failed)
    {
        return -1;
    }
    const int reachable = !path_closed || loop_continues[loop_depth - 1];
    if (!path_closed)
    {
        fprintf(destination, "    jump ^loop%d_test\n", loop);
    }
    path_closed = 0;
    if (reachable)
    {
        fprintf(destination, "^loop%d_test:\n", loop);
        return -1;
    }
    const int discard = source_stage_loop_output();
    if (discard >= 0)
    {
        destination = for_contexts[discard].step;
        source_debug_defer_begin(discard);
    }
    return discard;
}


/* EN: Emit the test branch or discard the unreachable tail, then resume at
 * the loop exit. The loop ID belongs to the active parser continuation.
 * RU: Вывести переход по условию или отбросить недостижимый хвост и продолжить
 * с выхода из цикла. Идентификатор принадлежит текущему продолжению разбора. */
void source_do_end(int loop, int discard, SourceCondition condition)
{
    if (discard >= 0)
    {
        source_debug_defer_end();
        source_debug_defer_flush(discard, 0);
        FILE *stream = for_contexts[discard].step;
        destination = for_contexts[discard].parent;
        for_contexts[discard].step = NULL;
        if (fclose(stream))
        {
            reject("cannot close discarded loop test");
        }
    }
    else if (!failed)
    {
        fprintf(destination, "    if %%v%d, ^loop%d_%s, ^loop%d_%s\n", condition.value,
            loop, condition.invert ? "end" : "body", loop, condition.invert ? "body" : "end");
        source_debug_event("do-branch", condition.value, "", debug_scopes[scope_depth], scope_depth, location);
    }
    if (!failed)
    {
        fprintf(destination, "^loop%d_end:\n", loop);
    }
    source_loop_leave();
    path_closed = 0;
}


/* Capture one borrowed table/string/key sequence and traverse its stable extent.
 * Tables snapshot keys and read live big payloads; immutable strings yield int
 * rune indexes/values; key sequences yield big indexes and retained key values.
 * Return compiler-owned loop/cursor IDs. Type, allocation and nesting errors are
 * sticky. VM roots retain captured owners without exposing their addresses. */
SourceIteration source_iteration_begin(int table)
{
    SourceIteration iteration;
    SourceCondition condition;
    int keys;
    int length;
    int index;
    int zero;
    FirType type = table_values[table];
    if (type != T_TABLE_BIG && type != T_STRING && type != T_KEYS)
    {
        reject("for-in requires table of big, string or key snapshot");
    }
    keys = type == T_TABLE_BIG ? table_operation(T_KEYS, "table.keys", table, -1) : table;
    /* Captured strings/key sequences are immutable: compute their extent once. */
    length = source_table_len(keys);
    if (type == T_STRING)
    {
        length = source_table_convert(length, 0);
    }
    zero = source_table_position(0);
    iteration.cell = table_operation(T_BIG_SLOT, "big.local", -1, -1);
    if (!failed)
    {
        fprintf(destination, "    big.store %%v%d, %%v%d\n", iteration.cell, zero);
    }
    iteration.loop = source_loop_begin();
    if (!failed)
    {
        if (blocks_used + 1 > FIR_BLOCKS)
        {
            reject("for-in cursor block limit exceeded");
        }
        else
        {
            blocks_used++;
            loop_iteration[loop_depth - 1] = 1;
        }
    }
    index = table_operation(T_I64, "big.load", iteration.cell, -1);
    condition.value = table_operation(T_BOOL, "big.lt.signed", index, length);
    condition.invert = 0;
    source_loop_condition(iteration.loop, condition);
    if (type == T_TABLE_BIG)
    {
        iteration.key = table_operation(T_TABLE_KEY, "keys.at", keys, index);
        iteration.value = source_table_load(source_table_index(table, iteration.key));
    }
    else
    {
        iteration.key = type == T_STRING ? source_table_convert(index, 2) : index;
        iteration.value = source_table_subscript(keys, iteration.key);
    }
    return iteration;
}


/* Finish one snapshot iteration after lexical bindings have retired. iteration
 * is a copied compiler continuation. Cursor arithmetic uses exact modulo-64 big
 * operations; the finite snapshot length bounds all reachable cursor values. */
void source_iteration_end(SourceIteration iteration)
{
    if (!failed && (!path_closed || loop_continues[loop_depth - 1]))
    {
        int index;
        int one;
        int next;
        if (!path_closed)
        {
            fprintf(destination, "    jump ^loop%d_step\n", iteration.loop);
        }
        fprintf(destination, "^loop%d_step:\n", iteration.loop);
        path_closed = 0;
        index = table_operation(T_I64, "big.load", iteration.cell, -1);
        one = source_table_position(1);
        next = table_operation(T_I64, "big.add", index, one);
        if (!failed)
        {
            fprintf(destination, "    big.store %%v%d, %%v%d\n", iteration.cell, next);
        }
    }
    source_loop_end(iteration.loop);
}


/* Bind iteration values after scope entry; key=-1 omits the optional key name.
 * iteration/key/value are compiler IDs; marks identify authored names. A single
 * value keeps its existing big/rune/key type, without a synthetic source binding.
 * Reject duplicate pair names before declarations. No runtime work occurs. */
void source_iteration_bind(SourceIteration iteration, int key, int value, SourceMark keymark, SourceMark valuemark)
{
    if (key == value)
    {
        reject("for-in requires distinct key and value names");
    }
    if (key >= 0)
    {
        source_restore(keymark);
        source_table_bind(key, iteration.key, 0, 1);
    }
    source_restore(valuemark);
    source_table_bind(value, iteration.value, 0, 1);
}


/* Admit one new function/block/loop statement on a still-open compiler CFG path. This
 * translation-only check preserves the first error; it emits no runtime code. */
void source_statement(void)
{
    if (!failed && path_closed)
    {
        reject("unreachable statement after path-closing transfer");
    }
}


/* EN: Close the path with break or continue. is_continue selects the nearest
 * loop test or step. A break can also target the nearest switch exit.
 * RU: Закрыть путь через break или continue. is_continue выбирает условие
 * или шаг ближайшего цикла. break может завершить ближайший switch. */
void source_loop_transfer(int is_continue)
{
    int active_loop;
    const char *target;
    source_statement();
    if (failed)
    {
        return;
    }
    if (!is_continue && source_switch_break())
    {
        return;
    }
    if (!loop_depth)
    {
        reject(is_continue ? "continue requires an enclosing loop" : "break requires an enclosing loop or switch");
        return;
    }
    active_loop = loop_depth - 1;
    if (source_cleanup_transfer(is_continue ? CleanupContinue : CleanupBreak, -1, 0))
    {
        return;
    }
    target = is_continue ? (loop_iteration[active_loop] ? "step" : "test") : "end";
    if (is_continue)
    {
        int context = loop_for_context[active_loop];
        int name;
        loop_continues[active_loop] = 1;
        if (context >= 0)
        {
            for (name = 0; name < for_contexts[context].names; name++)
            {
                for_contexts[context].ready[name] &= bindings[name] >= 0;
            }
        }
    }
    fprintf(destination, "    jump ^loop%d_%s\n", loop_id[active_loop], target);
    source_debug_event(is_continue ? "continue" : "break", -1, "", debug_scopes[scope_depth], scope_depth, location);
    path_closed = 1;
}
