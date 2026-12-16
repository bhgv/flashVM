/* Copyright (c) 2026 bhgv
 * EN: Stage AS3 protected regions and lower finally through a shared completion dispatch.
 * RU: Подготавливать защищённые области AS3 и выпускать единый блок finally для всех выходов.
 */

/* EN: Close private outputs left by an interrupted parse and clear the active regions.
 * RU: Закрыть черновые потоки прерванного разбора и сбросить активные области. */
static void source_cleanup_release(void)
{
    while (cleanup_depth)
    {
        FILE *body = cleanup_scopes[--cleanup_depth].body;
        if (body)
        {
            fclose(body);
        }
    }
    cleanup_active = NULL;
}


/* EN: Reserve count live FIR blocks for the current region or retain a source diagnostic.
 * RU: Зарезервировать count живых блоков FIR или сохранить диагностику исходника. */
static int cleanup_blocks(int count)
{
    if (blocks_used > FIR_BLOCKS - count)
    {
        reject("finally block limit exceeded");
        return 0;
    }
    blocks_used += count;
    return 1;
}


/* EN/RU: See source_abc_flow.h. / См. source_abc_flow.h. */
int source_abc_try(void)
{
    if (failed)
    {
        return -1;
    }
    if (cleanup_depth >= (int)(sizeof(cleanup_scopes) / sizeof(*cleanup_scopes)))
    {
        reject("exception block nesting limit exceeded");
        return -1;
    }
    source_promote_locals(0);
    if (failed)
    {
        return -1;
    }
    FILE *body = fir_temporary();
    if (!body)
    {
        reject("cannot allocate staged exception body");
        return -1;
    }
    SourceCleanup *region = &cleanup_scopes[cleanup_depth++];
    region->outer = cleanup_active;
    region->parent = destination;
    region->body = body;
    region->id = ++cleanup_serial;
    region->reason = table_value(T_I32_SLOT);
    region->value = table_value(T_AS_SLOT);
    region->loop_level = loop_depth;
    region->switch_level = switch_depth;
    region->actions = 0;
    cleanup_active = region;
    destination = body;
    fir_source_body_marks(body);
    return region->id;
}


/* EN: Store action and its optional payload in region before entering the shared body.
 * RU: Сохранить action и необязательное значение в region перед переходом в общий блок. */
static void save_completion(SourceCleanup *region, CleanupAction action, int value)
{
    char literal[32];
    snprintf(literal, sizeof(literal), "const.i32 %d", (int)action);
    const int reason = table_operation(T_I32, literal, -1, -1);
    if (!failed)
    {
        if (value >= 0)
        {
            fprintf(destination, "    as.store %%v%d, %%v%d\n", region->value, value);
        }
        fprintf(destination, "    i32.store %%v%d, %%v%d\n    jump ^cleanup%d_run\n",
            region->reason, reason, region->id);
        region->actions |= 1U << action;
    }
    path_closed = 1;
}


/* EN/RU: See lower.c. / См. lower.c. */
static int source_cleanup_transfer(CleanupAction action, int value, int switch_break)
{
    SourceCleanup *region = cleanup_active;
    if (failed || !region)
    {
        return 0;
    }
    if (action != CleanupReturn &&
        (switch_break ? switch_depth > region->switch_level : loop_depth > region->loop_level))
    {
        return 0;
    }
    save_completion(region, action, value);
    return 1;
}


/* EN/RU: See source_project.h. / См. source_project.h. */
void source_abc_return(int value)
{
    const FirType result = source_project_result_kind();
    const int returns_value = result != T_VOID;
    if (result == T_ANY && value < 0)
    {
        value = table_operation(T_ANY, "abc.nullish \"undefined\"", -1, -1);
    }
    if (returns_value != (value >= 0))
    {
        reject(returns_value ? "AS3 method requires a return value" : "void method cannot return a value");
        return;
    }
    if (source_cleanup_transfer(CleanupReturn, value, 0))
    {
        return;
    }
    if (!failed)
    {
        fputs("    return", destination);
        if (returns_value)
        {
            fprintf(destination, " %%v%d", value);
            source_debug_event(loop_depth ? "loop-return" : "return", value, "",
                debug_scopes[scope_depth], scope_depth, location);
        }
        fputc('\n', destination);
    }
    path_closed = 1;
}


/* EN: Append the staged output and release the stream owned by region.
 * RU: Записать черновой вывод и освободить поток, принадлежащий region. */
static void publish_protected_body(SourceCleanup *region)
{
    FILE *body = region->body;
    char bytes[4096];
    if (fflush(body) || fseek(body, 0, SEEK_SET))
    {
        reject("cannot rewind staged exception body");
    }
    while (!failed)
    {
        const size_t count = fread(bytes, 1, sizeof(bytes), body);
        if (fwrite(bytes, 1, count, destination) != count || ferror(body))
        {
            reject("cannot emit staged exception body");
        }
        if (count < sizeof(bytes))
        {
            break;
        }
    }
    if (fclose(body) && !failed)
    {
        reject("cannot close staged exception body");
    }
    region->body = NULL;
}


/* EN/RU: See source_abc_flow.h. / См. source_abc_flow.h. */
void source_abc_try_handlers(int id, int clauses, int all_closed, int has_finally)
{
    if (failed)
    {
        return;
    }
    if (!clauses && !has_finally)
    {
        reject("try requires catch or finally");
        return;
    }
    SourceCleanup *region = cleanup_active;
    if (clauses)
    {
        join_catches(id, all_closed);
    }
    const int route = has_finally || region->actions != 0;
    if (!failed && route && !path_closed)
    {
        save_completion(region, CleanupNormal, -1);
    }
    if (failed || (route && !cleanup_blocks(1 + 2 * has_finally)))
    {
        return;
    }
    destination = region->parent;
    fir_source_body_marks(destination);
    cleanup_active = region->outer;
    if (route)
    {
        const int initial = table_operation(T_ANY, "abc.nullish \"undefined\"", -1, -1);
        if (failed)
        {
            return;
        }
        fprintf(destination, "    %%v%d: i32.slot = i32.local\n    %%v%d: as.slot = as.local %%v%d\n",
            region->reason, region->value, initial);
    }
    if (!failed && has_finally)
    {
        fprintf(destination, "    abc.try ^cleanup%d_body, ^cleanup%d_catch\n^cleanup%d_body:\n", id, id, id);
    }
    if (!failed && clauses)
    {
        fprintf(destination, "    abc.try ^try%d_body, ^try%d_catch0\n^try%d_body:\n", id, id, id);
    }
    publish_protected_body(region);
    if (!failed && has_finally)
    {
        fprintf(destination, "^cleanup%d_catch:\n", id);
        const int thrown = table_operation(T_ANY, "abc.catch \"\"", -1, -1);
        save_completion(region, CleanupThrow, thrown);
    }
    if (!failed && route)
    {
        fprintf(destination, "^cleanup%d_run:\n", id);
        path_closed = 0;
    }
}


/* EN: Continue one recorded action from region after leaving its protected range.
 * RU: Продолжить action из region после выхода из защищённой области. */
static void resume_completion(const SourceCleanup *region, CleanupAction action)
{
    path_closed = 0;
    if (action == CleanupReturn || action == CleanupThrow)
    {
        const int value = action == CleanupThrow || source_project_result_kind() != T_VOID ?
            table_operation(T_ANY, "as.load", region->value, -1) : -1;
        if (action == CleanupReturn)
        {
            source_abc_return(value);
        }
        else
        {
            source_abc_throw(value);
        }
    }
    else if (action != CleanupNormal)
    {
        source_loop_transfer(action == CleanupContinue);
    }
}


/* EN/RU: See source_abc_flow.h. / См. source_abc_flow.h. */
void source_abc_try_end(int id)
{
    if (failed)
    {
        return;
    }
    const SourceCleanup *region = &cleanup_scopes[--cleanup_depth];
    if (path_closed || !region->actions)
    {
        return;
    }
    const int reason = table_operation(T_I32, "i32.load", region->reason, -1);
    unsigned pending = region->actions;
    for (CleanupAction action = CleanupReturn; !failed && pending; action++)
    {
        const unsigned bit = 1U << action;
        if (!(pending & bit))
        {
            continue;
        }
        pending &= ~bit;
        if (pending)
        {
            if (!cleanup_blocks(2))
            {
                return;
            }
            char literal[32];
            snprintf(literal, sizeof(literal), "const.i32 %d", (int)action);
            const int expected = table_operation(T_I32, literal, -1, -1);
            const int matches = table_operation(T_BOOL, "i32.eq", reason, expected);
            if (failed)
            {
                return;
            }
            fprintf(destination, "    if %%v%d, ^cleanup%d_action%d, ^cleanup%d_next%d\n^cleanup%d_action%d:\n",
                matches, id, action, id, action, id, action);
        }
        resume_completion(region, action);
        if (!failed && pending)
        {
            fprintf(destination, "^cleanup%d_next%d:\n", id, action);
        }
    }
}
