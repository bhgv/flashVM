/* Copyright (c) 2027 bhgv
 * EN: Verify bounded method results, resumable fallback and a source stop in the callee.
 * RU: Сверять результаты ограниченных методов, запасной путь и остановку внутри метода.
 */


/* EN: Check the real callee's accumulator and still-live countdown at line 27.
 * RU: Сверить накопитель и счётчик исходного метода на строке 27. */
FVM_Result invoke_loop_stop(FVM_Context *context, const FVM_DebugBreakpoint *point, void *data)
{
    unsigned int &stops = *static_cast<unsigned int *>(data);
    FVM_Value sum, counter;
    if (point->line != 27 || stops || fvm_crash_register(context, 0, 4, &sum) != FVM_OK || sum.type != FVM_VALUE_NUMBER ||
        sum.number != 16 || fvm_crash_register(context, 0, 1, &counter) != FVM_OK ||
        counter.type != FVM_VALUE_NUMBER || counter.number != 13)
    {
        return FVM_ERROR;
    }
    ++stops;
    return FVM_OK;
}


/* EN: Install the callee's source breakpoint before the script executes.
 * RU: До исполнения скрипта установить точку останова вызываемого метода. */
FVM_Result install_invoke_loop_stop(FVM_Context *context, void *data)
{
    const FVM_Result ready = fvm_debug_set_breakpoint_handler(context, invoke_loop_stop, data);
    return ready == FVM_OK ? fvm_debug_set_abc_source_breakpoint(context, "width", 27, 1) : ready;
}


/* EN: Compare both return paths and nested calls against interpretation at
 * each step limit. The over-budget fixture runs freely and with a short limit.
 * RU: Сравнить оба возврата и вложенные вызовы с интерпретатором на каждом
 * лимите. Случай исчерпания бюджета проверить без лимита и с малым пределом. */
bool verify_bounded_invokes(bool require)
{
    const char *answers[] = {"64", "24", "38", "720", "64"};
    for (int i = InvokeLoopDraw; i <= InvokeLoopNaN; ++i)
    {
        const InvokeCase test = static_cast<InvokeCase>(i);
        const Bytes swf = invoke_movie(test, 1, false);
        const Outcome base = play(swf, Modes[0], 0);
        if (base.status != FVM_OK || base.lines.size() != 2 || base.lines.back() != answers[i - InvokeLoopDraw])
        {
            std::fprintf(stderr, "Invoke loop testcase %d status %d work %lu result %s\n",
                i, base.status, base.work, base.lines.empty() ? "" : base.lines.back().c_str());
            return false;
        }
        const unsigned long limits = test == InvokeLoopBudget ? 96 : base.work;
        for (unsigned long limit = 0; limit <= limits; ++limit)
        {
            const Outcome ref = limit ? play(swf, Modes[0], limit) : base;
            for (size_t mode = 1; mode < 3; ++mode)
            {
                const Outcome out = play(swf, Modes[mode], limit);
                const bool admitted = !require || mode != 2 || limit || test == InvokeLoopBudget ||
                    (out.regions && out.native - out.regions == 1);
                if (!admitted || !general_same_outcome(ref, out))
                {
                    std::fprintf(stderr, "Invoke loop %d mode %d limit %lu work %lu/%lu status %d/%d native %lu regions %lu\n",
                        i, Modes[mode], limit, out.work, ref.work, out.status, ref.status, out.native, out.regions);
                    return false;
                }
            }
        }
    }
    const Bytes swf = invoke_movie(InvokeLoopDraw, 1, false, true);
    const Outcome base = play(swf, Modes[0], 0);
    for (size_t mode = 0; mode < 3; ++mode)
    {
        unsigned int stops = 0;
        const Outcome out = play(swf, Modes[mode], 0, install_invoke_loop_stop, &stops);
        if (stops != 1 || out.status != FVM_OK || !general_same_outcome(base, out))
        {
            std::fprintf(stderr, "Invoke loop breakpoint mode %d count %u status %d work %lu/%lu\n",
                Modes[mode], stops, out.status, out.work, base.work);
            return false;
        }
    }
    return true;
}

/* EN: Check direct dependencies, multiple drawing arguments and the full
 * interpreter fallback at each original work limit. A traced helper checks
 * that eligible sites cannot replay an effect.
 * RU: Сверить зависимости, несколько аргументов рисования и запасной путь
 * при каждом лимите. Трасса помощника выявляет повтор побочного эффекта. */
bool verify_dependent_invokes(bool require)
{
    const char *answers[] = {"14", "14", "38", "24", "24", "27", "27", "42"};
    for (int i = InvokeDependentDraw; i < InvokeCount + 2; ++i)
    {
        const bool observed = i >= InvokeCount;
        const InvokeCase test = i == InvokeCount ? InvokeDependentDraw :
            observed ? InvokeStoredLocal : static_cast<InvokeCase>(i);
        const Bytes swf = invoke_movie(test, 1, observed);
        const Outcome base = play(swf, Modes[0], 0);
        const size_t lines = observed ? 5 : 2;
        if (base.status != FVM_OK || base.lines.size() != lines ||
            base.lines.back() != answers[test - InvokeDependentDraw])
        {
            std::fprintf(stderr, "dependent case %d status %d lines %lu last %s\n",
                i, base.status, static_cast<unsigned long>(base.lines.size()),
                base.lines.empty() ? "" : base.lines.back().c_str());
            return false;
        }
        for (unsigned long limit = 0; limit <= base.work; ++limit)
        {
            const Outcome ref = limit ? play(swf, Modes[0], limit) : base;
            for (size_t mode = 1; mode < 3; ++mode)
            {
                const Outcome out = play(swf, Modes[mode], limit);
                const bool strict = require && mode == 2 && !limit && !observed &&
                    test != InvokeDependentGuard && test != InvokeStoredGuard;
                const bool fused = out.regions && out.native - out.regions == 1;
                if (!general_same_outcome(ref, out) || (strict && !fused))
                {
                    std::fprintf(stderr, "dependent %d mode %d limit %lu work %lu/%lu native %lu regions %lu\n",
                        test, Modes[mode], limit, out.work, ref.work, out.native, out.regions);
                    return false;
                }
            }
        }
    }
    return true;
}

/* EN: Compare both caller arms and the guard miss at every cutoff. A traced
 * callee makes accidental replay of a call visible even when the value agrees.
 * RU: Сверить обе ветви и отказ проверки на каждом лимите. Трасса метода
 * обнаруживает повтор вызова даже при совпадающем результате. */
bool verify_forward_paths(bool require)
{
    const InvokeCase cases[] = {InvokeForwardZero, InvokeForwardOne, InvokeForwardNaN, InvokeForwardMiss};
    const char *state[] = {"99", "charCodeAt", "charCodeAt", "24"};
    const char *value[] = {"12", "6", "6", "24"};
    for (size_t i = 0; i < sizeof(cases) / sizeof(*cases); ++i)
    {
        for (size_t trace = 0; trace < 2; ++trace)
        {
            const Bytes swf = invoke_movie(cases[i], 1, trace != 0);
            const Outcome ref = play(swf, Modes[0], 0);
            const size_t lines = trace ? 5 : 3;
            if (ref.status != FVM_OK || ref.lines.size() != lines ||
                ref.lines[lines - 2] != state[i] || ref.lines.back() != value[i])
            {
                std::fprintf(stderr, "forward path %lu trace %lu returned wrong state\n",
                    static_cast<unsigned long>(i), static_cast<unsigned long>(trace));
                return false;
            }
            for (unsigned long limit = 0; limit <= ref.work; ++limit)
            {
                const Outcome base = limit ? play(swf, Modes[0], limit) : ref;
                for (size_t mode = 1; mode < 3; ++mode)
                {
                    const Outcome out = play(swf, Modes[mode], limit);
                    const bool native = require && mode == 2 && !limit && !trace && cases[i] != InvokeForwardMiss;
                    const bool fused = out.regions == 1 && out.native == 2;
                    if (!general_same_outcome(base, out) || (native && !fused))
                    {
                        std::fprintf(stderr, "forward path %lu trace %lu mode %lu limit %lu work %lu/%lu regions %lu\n",
                            static_cast<unsigned long>(i), static_cast<unsigned long>(trace),
                            static_cast<unsigned long>(mode), limit, out.work, base.work, out.regions);
                        return false;
                    }
                }
            }
        }
    }
    return true;
}
