/* Copyright (c) 2026 bhgv
 * EN: Check source-named frame cells in the native AS3 Debug output.
 * RU: Проверить ячейки кадра с исходными именами в результате нативной сборки Debug.
 */


/* EN: Find a named local in the stopped activation and copy its value to out.
 * RU: Найти именованную переменную остановленной активации и скопировать значение в out. */
bool project_local(FVM_Context *context, const char *label, FVM_Value &out)
{
    const char *name = 0;
    size_t size = 0;
    for (size_t i = 0; fvm_crash_local(context, 0, i, &name, &size, &out) == FVM_OK; ++i)
    {
        if (std::string(name, size) == label)
        {
            return true;
        }
    }
    return false;
}


/* EN: Compare the named Number, Boolean and String values in the stopped application.
 * RU: Сравнить именованные значения Number, Boolean и String в остановленном приложении. */
bool scalar_project_locals(FVM_Context *context, double total, bool ready)
{
    FVM_Value value;
    return project_local(context, "total", value) && value.type == FVM_VALUE_NUMBER && value.number == total &&
        project_local(context, "ready", value) && value.type == FVM_VALUE_BOOLEAN && value.boolean == ready &&
        project_local(context, "step", value) && value.type == FVM_VALUE_NUMBER && value.number == 2 &&
        project_local(context, "label", value) && value.type == FVM_VALUE_STRING &&
        std::string(value.string, fvm_value_string_size(&value)) == "fixed";
}


/* EN: Observe both kinds of named cells after assignment and at consecutive source points.
 * RU: Прочитать оба вида именованных ячеек после присваивания в соседних точках исходника. */
FVM_Result project_local_stop(FVM_Context *context, const FVM_DebugBreakpoint *point, void *data)
{
    Probe &probe = *static_cast<Probe *>(data);
    FVM_DebugFrame frame;
    if (fvm_debug_frame_at(context, 0, &frame) != FVM_OK || frame.engine != probe.engine)
    {
        return FVM_ERROR;
    }
    if (!point->line && !probe.stops)
    {
        return fvm_debug_step_source(context, 0);
    }
    if (!point->source || std::strcmp(point->source, FVM_ABC_IDE_SOURCE))
    {
        return FVM_ERROR;
    }
    FVM_Value detail, text, increment, enabled;
    switch (++probe.stops)
    {
    case 1:
        return fvm_debug_set_abc_source_breakpoint(context, FVM_ABC_IDE_SOURCE, 63, 1);
    case 2:
        if (point->line == 63 && project_local(context, "detail", detail) && detail.type == FVM_VALUE_STRING &&
            std::string(detail.string, fvm_value_string_size(&detail)) == "4294967294!" &&
            project_local(context, "text", text) && text.type == FVM_VALUE_STRING &&
            std::string(text.string, fvm_value_string_size(&text)) == "4294967294" &&
            project_local(context, "increment", increment) && increment.type == FVM_VALUE_NUMBER && increment.number == 4 &&
            project_local(context, "enabled", enabled) && enabled.type == FVM_VALUE_BOOLEAN && !enabled.boolean)
        {
            return fvm_debug_set_abc_source_breakpoint(context, FVM_ABC_IDE_SOURCE, 67, 1);
        }
        break;
    case 3:
        if (point->line == 67 && project_local(context, "detail", detail) && detail.type == FVM_VALUE_UNDEFINED)
        {
            const char condition[] = "total == 7 && !ready";
            return fvm_debug_set_abc_source_condition(context, FVM_ABC_IDE_SOURCE, 321,
                condition, sizeof(condition) - 1);
        }
        break;
    case 4:
        if (point->line == 321 && scalar_project_locals(context, 7, false))
        {
            return fvm_debug_set_abc_source_breakpoint(context, FVM_ABC_IDE_SOURCE, 323, 1);
        }
        break;
    case 5:
        if (point->line == 323 && scalar_project_locals(context, 9, true))
        {
            return FVM_OK;
        }
        break;
    }
    std::fprintf(stderr, "Unexpected source local at stop %u on line %lu\n", probe.stops, point->line);
    return FVM_ERROR;
}


/* EN: Run the native Debug movie with local inspection in the selected execution mode.
 * RU: Выполнить нативный фильм Debug с просмотром переменных в заданном режиме исполнения. */
bool verify_project_locals(FVM_Runtime *runtime, FVM_ExecutionMode mode, const Bytes &image)
{
    FVM_Context *context = 0;
    if (image.empty() || fvm_context_create(runtime, &context) != FVM_OK)
    {
        return false;
    }
    Probe probe = {0, mode == FVM_EXECUTION_JIT && fvm_jit_available() ?
        FVM_CRASH_ENGINE_JIT : FVM_CRASH_ENGINE_INTERPRETER, false, std::string()};
    Trace output;
    const bool ready = fvm_execution_set_mode(context, mode, 0) == FVM_OK &&
        fvm_debug_set_breakpoint_handler(context, project_local_stop, &probe) == FVM_OK &&
        fvm_debug_step_action(context) == FVM_OK;
    const FVM_Result result = ready ? first_frame(image, output, context) : FVM_ERROR;
    const bool passed = result == FVM_OK && probe.stops == 5;
    std::printf("Native AS3 locals mode %d, %u stops, result %d, %s\n",
        mode, probe.stops, result, passed ? "PASS" : "FAIL");
    fvm_context_destroy(context);
    return passed;
}
