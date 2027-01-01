/* Copyright (c) 2027 bhgv
 * EN: Step across the unmarked false edge in the Steps.as3 lesson.
 * RU: Пройти шагом через неразмеченное ребро ложной ветви урока Steps.as3.
 */


/* EN: Reproduce the compiler's iftrue, jump-to-else and empty else jump.
 * The latter inherits the skipped return's line in the byte stream.
 * RU: Воспроизвести iftrue, переход к else и пустой переход из else.
 * В потоке байткода последний наследует строку пропущенного return. */
Bytes steps_movie(int total)
{
    const unsigned char pools[] = {16, 0, 46, 0, 1, 1, 1, 3};
    Bytes abc(pools, pools + sizeof(pools));
    string(abc, "trace");
    string(abc, "Steps.as3");
    const unsigned char declarations[] = {2, 0x16, 0, 1, 2, 7, 1, 1,
        1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 1};
    abc.insert(abc.end(), declarations, declarations + sizeof(declarations));
    const unsigned char code[] = {
        0xd0, 0x30, 0x24, 2, 0xd5, 0x24, static_cast<unsigned char>(total), 0xd6,
        0xf1, 2, 0xf0, 26, 0xd2, 0x24, 0, 0xae, 0x11, 4, 0, 0, 0x10, 10, 0, 0,
        0xf0, 27, 0x5d, 1, 0x24, 0, 0x4f, 1, 1, 0x47,
        0x10, 0, 0, 0,
        0xf0, 29, 0x5d, 1, 0xd1, 0xd2, 0xa3, 0x4f, 1, 1, 0x47};
    body(abc, 0, 3, 3, 0, 1, code, sizeof(code));
    return movie(abc, 0);
}


/* EN: Both source-step commands must follow the actual comparison.
 * RU: Обе команды шага по исходнику должны учитывать результат сравнения. */
struct StepsProbe
{
    int total;           /* Argument shown by Watch. */
    int over;            /* Step over or step into. */
    unsigned int stops; /* Expect the condition and one executed return. */
};


/* EN: Compare point and the two live locals in context with the expected
 * branch in data. Request one step from line 26 and fail on an extra stop.
 * RU: Сверить точку point и две переменные context с ожидаемой ветвью из
 * data. Запросить один шаг со строки 26 и отклонить лишнюю остановку. */
FVM_Result steps_stop(FVM_Context *context, const FVM_DebugBreakpoint *point, void *data)
{
    StepsProbe &probe = *static_cast<StepsProbe *>(data);
    const unsigned long expected = !probe.stops ? 26 : probe.total > 0 ? 29 : 27;
    if (probe.stops >= 2 || point->line != expected || !number(context, 1, 2) || !number(context, 2, probe.total))
    {
        std::fprintf(stderr, "Steps total %d expected line %lu, got %lu\n", probe.total, expected, point->line);
        return FVM_ERROR;
    }
    ++probe.stops;
    return probe.stops == 1 ? fvm_debug_step_source(context, probe.over) : FVM_OK;
}


/* EN: Run without external SWF fixtures. Keep the explicit point on the
 * skipped return armed, so neither kind of source stop may fire there.
 * RU: Выполнить без внешних SWF. Оставить точку на пропускаемом return
 * активной, проверяя и шаг, и явную точку останова. */
bool verify_steps(FVM_Runtime *runtime)
{
    const FVM_ExecutionMode modes[] = {FVM_EXECUTION_INTERPRETER, FVM_EXECUTION_LEGACY_JIT, FVM_EXECUTION_JIT};
    const int totals[] = {3, 0, -3};
    for (size_t t = 0; t < sizeof(totals) / sizeof(*totals); ++t)
    {
        const Bytes image = steps_movie(totals[t]);
        for (size_t m = 0; m < sizeof(modes) / sizeof(*modes); ++m)
        {
            for (int over = 0; over <= 1; ++over)
            {
                FVM_Context *context = 0;
                if (fvm_context_create(runtime, &context) != FVM_OK)
                {
                    return false;
                }
                StepsProbe probe = {totals[t], over, 0};
                Trace output;
                const bool passed = fvm_execution_set_mode(context, modes[m], 0) == FVM_OK &&
                    fvm_debug_set_breakpoint_handler(context, steps_stop, &probe) == FVM_OK &&
                    fvm_debug_set_abc_source_breakpoint(context, "Steps.as3", 26, 1) == FVM_OK &&
                    fvm_debug_set_abc_source_breakpoint(context, "Steps.as3", 27, 1) == FVM_OK &&
                    first_frame(image, output, context) == FVM_OK && probe.stops == 2 &&
                    output.lines.size() == 1 && output.lines[0] == (totals[t] > 0 ? "0.666666666666667" : "0");
                fvm_context_destroy(context);
                if (!passed)
                {
                    std::fprintf(stderr, "Steps source mode %d over %d total %d stops %u\n",
                        modes[m], over, totals[t], probe.stops);
                    return false;
                }
            }
        }
    }
    std::puts("PASS Steps.as3 source branches in all three modes");
    return true;
}
