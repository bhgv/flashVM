/* Copyright (c) 2026 bhgv
 * EN: Stage branches, checked returns and counted loops.
 * RU: Подготавливать ветвления, проверяемые возвраты и циклы со счётчиком.
 */

/* Prepare one structured conditional before its condition executes. Promote
 * initialized locals, snapshot incoming IDs and reserve true/false blocks.
 * Return a copied parser choice. Limits/errors are sticky; no VM/GC runs here. */
SourceChoice source_choice_begin(void)
{
    SourceChoice choice;
    SourceChoiceState *state;
    choice.choice = ++conditional_serial;
    choice.yes_closed = 0;
    if (failed)
    {
        return choice;
    }
    if (conditional_depth >= 64 || choice.choice >= FIR_BLOCKS / 2 || blocks_used + 2 > FIR_BLOCKS)
    {
        reject("conditional nesting/block limit exceeded");
        return choice;
    }
    source_promote_locals(1);
    state = &choices[choice.choice];
    state->names = name_count;
    memcpy(state->incoming, bindings, (size_t)name_count * sizeof(bindings[0]));
    memcpy(state->incoming_cells, table_cells, (size_t)name_count * sizeof(table_cells[0]));
    conditional_scope[conditional_depth++] = scope_depth;
    blocks_used += 2;
    return choice;
}


/* Emit normalized condition edges and open the true arm of a copied choice.
 * condition and choice are parser values. Initialized outer cells carry branch
 * writes; authored if spans remain stable. No runtime value is evaluated here. */
void source_choice_test(SourceChoice choice, SourceCondition condition)
{
    if (!failed)
    {
        fprintf(destination,
                "    if %%v%d, ^loopif%d_%s, ^loopif%d_%s\n^loopif%d_yes:\n",
                condition.value,
                choice.choice,
                condition.invert ? "no" : "yes",
                choice.choice,
                condition.invert ? "yes" : "no",
                choice.choice);
        source_debug_event(
            loop_depth ? "loop-if" : "branch", condition.value, "", debug_scopes[scope_depth], scope_depth, location);
    }
    path_closed = 0;
}


/* Finish a borrowed choice's true arm, save its exit and restore incoming IDs
 * before opening the false arm. Closed paths need no edge to the eventual join.
 * Only compiler arrays are copied; actual payload mutation happens in the VM. */
void source_choice_else(SourceChoice *choice)
{
    choice->yes_closed = path_closed;
    if (!failed)
    {
        SourceChoiceState *state = &choices[choice->choice];
        size_t bytes = (size_t)state->names * sizeof(bindings[0]);
        memcpy(state->yes, bindings, bytes);
        memcpy(state->yes_cells, table_cells, bytes);
        memcpy(bindings, state->incoming, bytes);
        memcpy(table_cells, state->incoming_cells, bytes);
        if (!path_closed)
        {
            fprintf(destination, "    jump ^loopif%d_join\n", choice->choice);
        }
        fprintf(destination, "^loopif%d_no:\n", choice->choice);
    }
    path_closed = 0;
}


/* Merge open exits of a copied choice and reserve a join only when reachable.
 * One surviving arm contributes its initialization facts. Two open arms meet
 * those facts and use the same dominating typed cell. No SSA value from one
 * predecessor is emitted on the other path. Terminal sibling environments stay
 * independent. Errors discard the entire staged request, including debug data. */
void source_choice_end(SourceChoice choice)
{
    int both_closed = choice.yes_closed && path_closed;
    if (!failed)
    {
        SourceChoiceState *state = &choices[choice.choice];
        size_t bytes = (size_t)state->names * sizeof(bindings[0]);
        int name;
        if (!choice.yes_closed && !path_closed)
        {
            for (name = 0; name < state->names; name++)
            {
                /* Both open paths must initialize an incoming uninitialized local.
                 * The value ID is a last-write hint only; reads use its common cell. */
                bindings[name] = state->incoming[name] >= 0                     ? state->incoming[name]
                                 : state->yes[name] >= 0 && bindings[name] >= 0 ? state->yes[name]
                                                                                : -1;
                table_cells[name] = state->incoming_cells[name];
            }
        }
        else if (!choice.yes_closed)
        {
            memcpy(bindings, state->yes, bytes);
            memcpy(table_cells, state->yes_cells, bytes);
        }
        else if (both_closed)
        {
            memcpy(bindings, state->incoming, bytes);
            memcpy(table_cells, state->incoming_cells, bytes);
        }
        if (!both_closed)
        {
            if (blocks_used + 1 > FIR_BLOCKS)
            {
                reject("conditional join block limit exceeded");
            }
            else
            {
                blocks_used++;
            }
        }
        if (!failed && !path_closed)
        {
            fprintf(destination, "    jump ^loopif%d_join\n", choice.choice);
        }
        if (!failed && !both_closed)
        {
            fprintf(destination, "^loopif%d_join:\n", choice.choice);
        }
    }
    path_closed = both_closed;
    if (conditional_depth)
    {
        conditional_depth--;
    }
}


/* Return a borrowed declared numeric SSA result from any structured function path. The ordinary function
 * return emitter owns trace/type rules; mark this path closed so loop/if cleanup
 * emits no trailing edge. No native owner escapes and no partial statement runs. */
void source_flow_return(int value)
{
    source_statement();
    if (source_table_profile())
    {
        source_table_return(value);
    }
    else
    {
        source_return(value);
    }
    if (!failed)
    {
        source_debug_event(
            loop_depth ? "loop-return" : "return", value, "", debug_scopes[scope_depth], scope_depth, location);
    }
    path_closed = 1;
}


/* Require every reachable function exit to return its declared numeric value. No parameters,
 * owners or runtime calls. A potentially zero-iteration loop never proves total
 * return by itself; a missing return rejects staged FIR/debug publication. */
void source_flow_finish(void)
{
    if (!failed && !path_closed)
    {
        reject(source_project_active() ? "function may finish without returning its declared value" :
            "function may finish without returning its declared numeric value");
    }
    if (!failed)
    {
        terminal = 1;
    }
}


/* Allocate a compiler-private step stream after initializer emission. Return a
 * copied parser continuation; failures keep context=-1 and prevent publication.
 * The enclosing source_release closes any stream left by syntax-error recovery. */
SourceFor source_for_begin(void)
{
    SourceFor control;
    int context;
    control.loop = 0;
    control.context = -1;
    if (failed)
    {
        return control;
    }
    control.loop = source_loop_begin();
    if (failed)
    {
        return control;
    }
    if (blocks_used + 1 > FIR_BLOCKS)
    {
        reject("for step block limit exceeded");
        return control;
    }
    context = source_stage_loop_output();
    if (context < 0)
    {
        return control;
    }
    control.context = context;
    loop_for_context[loop_depth - 1] = context;
    for_contexts[context].names = name_count;
    memset(for_contexts[context].required, 0, sizeof(for_contexts[context].required));
    memset(for_contexts[context].ready, 1, sizeof(for_contexts[context].ready));
    loop_iteration[loop_depth - 1] = 1;
    blocks_used++;
    return control;
}


/* Emit a constant bool for an omitted for condition. Return a copied typed
 * parser condition; no runtime allocation or implicit numeric truthiness occurs. */
SourceCondition source_for_true(void)
{
    SourceCondition condition;
    condition.value = table_operation(T_BOOL, "const.bool true", -1, -1);
    condition.invert = 0;
    return condition;
}


/* Capture a borrowed continuation's header step rather than executing it before
 * the body. Only one header can be captured at a time; nested bodies own separate
 * retained streams. Debug records keep authored source marks in their own stream. */
void source_for_step_begin(SourceFor control)
{
    if (failed || control.context < 0)
    {
        return;
    }
    if (for_step_context >= 0)
    {
        reject("nested for header capture is unsupported");
        return;
    }
    memcpy(for_contexts[control.context].incoming,
           bindings,
           (size_t)for_contexts[control.context].names * sizeof(bindings[0]));
    for_step_context = control.context;
    source_debug_defer_begin(control.context);
    destination = for_contexts[control.context].step;
}


/* Restore emission after a parsed header even when semantic validation failed.
 * control is parser-owned; do not close the retained stream until end/release.
 * Restore header-entry facts so staged writes cannot initialize the first body. */
void source_for_step_end(SourceFor control)
{
    if (control.context >= 0)
    {
        SourceForContext *context = &for_contexts[control.context];
        destination = context->parent;
        memcpy(bindings, context->incoming, (size_t)context->names * sizeof(bindings[0]));
    }
    for_step_context = -1;
    source_debug_defer_end();
}


/* Emit the buffered step only when normal fallthrough or continue reaches it.
 * control is a copied parser continuation. Release its owned stream on every
 * path, never close the borrowed parent. Intersect ordinary fallthrough with
 * captured continue facts before admitting deferred header reads. Missing proofs
 * report the original read mark; unreachable steps need no proof or debug sites.
 * Read/write/close failures are sticky source errors; the outer API discards
 * staged FIR/debug output atomically. */
void source_for_end(SourceFor control)
{
    SourceForContext *context;
    char buffer[4096];
    size_t count;
    int reachable;
    if (control.context < 0)
    {
        return;
    }
    context = &for_contexts[control.context];
    destination = context->parent;
    reachable = !failed && (!path_closed || loop_continues[loop_depth - 1]);
    if (reachable)
    {
        int name;
        for (name = 0; name < context->names && !failed; name++)
        {
            if (!path_closed)
            {
                context->ready[name] &= bindings[name] >= 0;
            }
            if (context->required[name] && !context->ready[name])
            {
                source_restore(context->origin[name]);
                reject("for step read requires initialization on every incoming path");
            }
        }
    }
    if (reachable && !failed)
    {
        if (!path_closed)
        {
            fprintf(destination, "    jump ^loop%d_step\n", control.loop);
        }
        fprintf(destination, "^loop%d_step:\n", control.loop);
        if (fflush(context->step) || fseek(context->step, 0, SEEK_SET))
        {
            reject("cannot rewind staged for step");
        }
        while (!failed && (count = fread(buffer, 1, sizeof(buffer), context->step)) != 0)
        {
            if (fwrite(buffer, 1, count, destination) != count)
            {
                reject("cannot emit staged for step");
            }
        }
        if (ferror(context->step))
        {
            reject("cannot read staged for step");
        }
        if (!failed)
        {
            fprintf(destination, "    jump ^loop%d_test\n", control.loop);
        }
    }
    source_debug_defer_flush(control.context, reachable && !failed);
    if (!failed)
    {
        fprintf(destination, "^loop%d_end:\n", control.loop);
        source_debug_event("for-end", -1, "", debug_scopes[scope_depth], scope_depth, location);
    }
    if (fclose(context->step))
    {
        reject("cannot close staged for step");
    }
    context->step = NULL;
    source_loop_leave();
    path_closed = 0;
}
