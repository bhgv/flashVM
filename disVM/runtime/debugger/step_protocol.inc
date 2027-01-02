/* Copyright (c) 2026 bhgv
 * EN: Admit raw steps or bounded Dis PC ranges supplied by the controller.
 * RU: Принимать обычные шаги или ограниченные диапазоны Dis PC от контроллера.
 */


/* EN: Consume a space and a decimal field without truncating on overflow.
 * RU: Прочитать пробел и десятичное поле с проверкой переполнения. */
static int step_number(const char **suffix, unsigned long *number)
{
    if (**suffix != ' ' || !isdigit((unsigned char)(*suffix)[1]))
    {
        return 0;
    }
    errno = 0;
    char *end;
    *number = strtoul(*suffix + 1, &end, 10);
    *suffix = end;
    return !errno;
}


/* EN: Install a one-shot step under the target gate. For an optional interval,
 * verify both the origin PC and the stop number against the frozen publication.
 * RU: Поставить одноразовый шаг под блокировкой задачи. Проверить начальный PC
 * и номер остановки диапазона по замороженному состоянию задачи. */
static void admit_step(DebugTarget *target, const char *verb, const char *suffix, char *output, size_t capacity)
{
    if (!target->native_ready || !target->requested || target->fault || !target->boundary)
    {
        snprintf(output, capacity, "{\"ok\":false,\"error\":\"step requires instruction-boundary pause\"}\n");
        return;
    }
    unsigned long pc = 0;
    unsigned long end = 0;
    unsigned long steps;
    int finish = !strcmp(verb, "finish");
    const DVM_DiagnosticLocation *location = &target->location;
    if (*suffix && (finish || !step_number(&suffix, &pc) || !step_number(&suffix, &end) ||
        !step_number(&suffix, &steps) || *suffix || !(location->flags & DVM_LOCATION_VALID) ||
        pc != (unsigned long)location->next_pc || end <= pc || end > (unsigned long)location->nprog ||
        steps != target->steps))
    {
        snprintf(output, capacity, "{\"ok\":false,\"error\":\"invalid or stale step interval\"}\n");
        return;
    }
    dvm_debug_clear_step(target);
    target->step_after = 1;
    target->step_over = strcmp(verb, "step") ? target->registers.FP : NULL;
    target->step_out = finish;
    if (end)
    {
        target->step_frame = target->registers.FP;
        target->step_module = target->registers.M;
        target->step_pc = (int)pc;
        target->step_end = (int)end;
    }
    target->requested = 0;
    target->guard_error = 0;
    target->migration_requested = 0;
    target->state = DebugRunning;
    fvm_port_sync_signal_all(target->wake);
    dvm_debug_notice_key(target->local_key);
    snprintf(output, capacity, "{\"ok\":true,\"accepted\":true}\n");
}
