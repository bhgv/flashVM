/* Copyright (c) 2026 bhgv
 * EN: Stage the complete initializer before writing one SWO.
 * RU: Собрать полный инициализатор до записи SWO.
 */

/* EN: Lower a verified module and publish it only after action and branch checks.
 * RU: Понизить проверенный модуль и записать после проверки команд и переходов. */
int fir_object_debug(FILE *output, FirModule *module, unsigned source_unit, char *error, size_t capacity)
{
    if (source_unit > FVM_AVM1_SOURCE_UNIT_MAX)
    {
        snprintf(error, capacity, "invalid AVM1 source unit");
        return 0;
    }
    if (!fir_object_admit(module, error, capacity))
    {
        return 0;
    }
    Bytes actions = {0};
    actions.source_unit = source_unit;
    actions.data = malloc(FIR_OBJECT_LIMIT);
    if (!actions.data)
    {
        snprintf(error, capacity, "out of memory");
        return 0;
    }
    size_t definition = 0, body = 0;
    if (module->avm1_frame)
    {
        text(&actions, "_root");
        byte(&actions, 0x1c); /* GetVariable */
        text(&actions, module->avm1_method[0] ? module->avm1_method + 1 : "onEnterFrame");
        if (module->avm1_asinc && module->avm1_capture_count)
        {
            capture_names(&actions, module);
        }
        definition = define_begin(&actions, module, &body);
    }
    int ok = emit_actions(&actions, module, 0, error, capacity);
    if (ok && module->avm1_frame)
    {
        ok = define_end(&actions, definition, body);
        if (ok && module->avm1_asinc)
        {
            dispatch_worker(&actions, module, 0);
        }
        if (ok)
        {
            byte(&actions, 0x4f); /* SetMember */
            byte(&actions, 0); /* End initializer. */
        }
        if (!ok || actions.failed)
        {
            snprintf(error, capacity, "AVM1 frame body exceeds its action size limit");
            ok = 0;
        }
    }
    if (ok)
    {
        ok = fir_object_write(output, module, actions.data, actions.n, error, capacity);
    }
    free(actions.data);
    return ok;
}


/* EN/RU: Normal object emission without debugger metadata. / Штатная сборка без меток отладчика. */
int fir_object(FILE *output, FirModule *module, char *error, size_t capacity)
{
    return fir_object_debug(output, module, 0, error, capacity);
}
