/* Copyright (c) 2027 bhgv
 * EN: Check complete counted callees inside restartable caller loops.
 * RU: Проверить целые методы со счётчиком внутри возобновляемых вызывающих циклов.
 */


/* EN: Add the typed argument to the receiver field on each visit. With an
 * entry-dependent count, the same parameter supplies the bound and addend.
 * RU: На каждом проходе прибавлять типизированный аргумент к полю получателя.
 * В динамическом варианте тот же параметр задаёт границу и слагаемое. */
Bytes sliced_counted_callee(bool dynamic)
{
    const unsigned char init[] = {0xd0, 0x30};
    Bytes code(init, init + sizeof(init));
    if (dynamic)
    {
        code.push_back(0xd1);
    }
    else
    {
        const unsigned char bound[] = {0x24, 3};
        append(code, bound);
    }
    code.push_back(0xd6);
    const size_t head = code.size();
    const unsigned char step[] = {0xd0, 0x2a, 0x66, 5, 0xd1, 0xa0, 0x61, 5, 0xc3, 2, 0xd2};
    append(code, step);
    link(code, branch(code, 0x11), head);
    code.push_back(0x47);
    return code;
}


/* EN: Alternate the receiver on the back edge and pass a different Number
 * to each fixed-count call. The loop touches fields only through the callee.
 * RU: На обратном ребре чередовать получателя и передавать вызовам разные Number.
 * Разные аргументы используются при постоянной границе. Поля меняет вызываемый метод. */
Bytes sliced_counted_caller(bool ordinary_return, bool dynamic)
{
    const unsigned char init[] = {0xd0, 0x30, 0xd2, 0x63, 4};
    Bytes code(init, init + sizeof(init));
    const size_t enter = branch(code, 0x10);
    const size_t head = code.size();
    const unsigned char parity[] = {0x62, 4, 0x24, 1, 0xa8};
    append(code, parity);
    const size_t even = branch(code, 0x12);
    const unsigned char own[] = {0xd0, 0xd3, 0x4f, 6, 1};
    append(code, own);
    const size_t join = branch(code, 0x10);
    link(code, even, code.size());
    const unsigned char receiver[] = {0xd1, 0xd3};
    append(code, receiver);
    if (!dynamic)
    {
        const unsigned char amount[] = {0x24, 1, 0xa0};
        append(code, amount);
    }
    const unsigned char call[] = {0x4f, 6, 1};
    append(code, call);
    link(code, join, code.size());
    const unsigned char step[] = {0xc3, 4};
    append(code, step);
    link(code, enter, code.size());
    const unsigned char condition[] = {0x62, 4, 0x24, 0};
    append(code, condition);
    link(code, branch(code, 0x17), head);
    if (ordinary_return)
    {
        const unsigned char allocation[] = {0x56, 0, 0x29};
        append(code, allocation);
    }
    const unsigned char result[] = {0xd0, 0x66, 5, 0xd1, 0x66, 5, 0xa0, 0x48};
    append(code, result);
    return code;
}


/* EN: Compare both caller entries. A field probe must see only completed
 * callee effects and exactly one machine entry per observed dose.
 * RU: Сверить оба входа в вызывающий метод. Наблюдатель поля должен видеть
 * эффекты целых вызовов и ровно один машинный вход на порцию. */
bool verify_sliced_counted_callee(bool alias, bool ordinary_return, bool dynamic, bool require)
{
    const Bytes run = sliced_counted_caller(ordinary_return, dynamic);
    const Bytes bump = sliced_counted_callee(dynamic);
    const Bytes swf = sliced_field_movie(SlicedLinearCall, alias, dynamic ? 3 : 1, 1000, &run, false, &bump);
    const Outcome base = play(swf, Modes[0], 0);
    const char *fixed_answers[] = {alias ? "9020" : "4530", alias ? "4510" : "1510", alias ? "4510" : "3020"};
    const char *dynamic_answers[] = {alias ? "18020" : "9030", alias ? "9010" : "4510", alias ? "9010" : "4520"};
    const char *const *answers = dynamic ? dynamic_answers : fixed_answers;
    const std::vector<std::string> expected(answers, answers + 3);
    if (base.status != FVM_OK || base.lines != expected)
    {
        return false;
    }
    for (size_t mode = 1; mode < sizeof(Modes) / sizeof(*Modes); ++mode)
    {
        SlicedFieldProbe probe = SlicedFieldProbe();
        probe.loop_gate = ordinary_return;
        const Outcome out = play(swf, Modes[mode], 0, install_sliced_field_probe, &probe);
        const unsigned long wrappers = (alias ? 3 : 4) + (ordinary_return ? 0 : 1);
        const unsigned long addend = dynamic ? 9 : 3;
        const bool resumed = full_sliced_field_doses(probe, 2) &&
            (ordinary_return || (out.regions > 2 && out.native == wrappers + out.regions)) &&
            probe.first > 10 && probe.second > probe.first &&
            static_cast<unsigned long>(probe.first - 10) % addend == 0 &&
            static_cast<unsigned long>(probe.second - 10) % addend == 0;
        if (!general_same_outcome(base, out) || (require && mode == 2 && !resumed))
        {
            std::fprintf(stderr, "sliced callee alias %d ordinary %d dynamic %d mode %d work %lu/%lu native %lu regions %lu checkpoint %lu..%lu..%lu fields %.0f..%.0f\n",
                alias, ordinary_return, dynamic, Modes[mode], out.work, base.work, out.native, out.regions,
                probe.work.before, probe.work.resumed[0], probe.work.resumed[1], probe.first, probe.second);
            return false;
        }
        const unsigned long after = probe.work.resumed[0];
        if (after)
        {
            for (unsigned long limit = after - 4; limit <= after + 48; ++limit)
            {
                const Outcome reference = play(swf, Modes[0], limit);
                const Outcome limited = play(swf, Modes[mode], limit);
                if (!general_same_outcome(reference, limited))
                {
                    std::fprintf(stderr, "sliced callee budget mode %d limit %lu dynamic %d work %lu/%lu status %d/%d\n",
                        Modes[mode], limit, dynamic, limited.work, reference.work, limited.status, reference.status);
                    return false;
                }
            }
        }
        if (require && mode == 2 && !ordinary_return)
        {
            SlicedFieldProbe canceled = SlicedFieldProbe();
            canceled.work.cancel_at = after + 1;
            const Outcome stopped = play(swf, Modes[mode], 0, install_sliced_field_probe, &canceled);
            if (stopped.status != FVM_ERROR || !stopped.lines.empty() || stopped.regions != 2 ||
                stopped.work != probe.work.resumed[1] || stopped.work != canceled.work.canceled ||
                canceled.last != probe.second)
            {
                std::fprintf(stderr, "sliced callee canceled after %lu (expected %lu), field %.0f (expected %.0f)\n",
                    stopped.work, probe.work.resumed[1], canceled.last, probe.second);
                return false;
            }
        }
    }
    return true;
}


/* EN: Admit a long input-dependent callee and charge the same bytecode as
 * the interpreter when the budget expires before or inside it.
 * RU: Допустить длинный метод с входной границей и сверить учёт команд
 * при исчерпании бюджета до входа и внутри метода. */
bool verify_long_sliced_callee(bool require)
{
    const Bytes run = sliced_counted_caller(false, true);
    const Bytes bump = sliced_counted_callee(true);
    const Bytes swf = sliced_field_movie(SlicedLinearCall, false, 700, 2, &run, false, &bump);
    const unsigned long limits[] = {0, 129, FVM_AVM2_REGISTER_POLL_WORK + 17};
    for (size_t i = 0; i < sizeof(limits) / sizeof(*limits); ++i)
    {
        const Outcome base = play(swf, Modes[0], limits[i]);
        for (size_t mode = 1; mode < sizeof(Modes) / sizeof(*Modes); ++mode)
        {
            const Outcome out = play(swf, Modes[mode], limits[i]);
            if (!general_same_outcome(base, out) || (require && mode == 2 && i == 0 && out.regions < 2))
            {
                std::fprintf(stderr, "sliced callee over quantum mode %d limit %lu regions %lu\n",
                    Modes[mode], limits[i], out.regions);
                return false;
            }
        }
    }
    return true;
}


/* EN: Exercise both distinct and overlapping fields and both region gates.
 * RU: Проверить разные и совпадающие поля, оба вида входов в машинный участок. */
bool verify_sliced_callees(bool require)
{
    return verify_sliced_counted_callee(false, false, false, require) &&
        verify_sliced_counted_callee(true, false, false, require) &&
        verify_sliced_counted_callee(false, true, false, require) &&
        verify_sliced_counted_callee(true, true, false, require) &&
        verify_sliced_counted_callee(false, false, true, require) &&
        verify_sliced_counted_callee(true, true, true, require) &&
        verify_long_sliced_callee(require);
}


/* EN: Time complete isolated playback of the same SWF in alternating modes.
 * RU: Измерить полное изолированное исполнение одного SWF в чередующихся режимах. */
bool measure_sliced_calls(const Bytes &swf, const char *answer)
{
    const Outcome base = play(swf, Modes[0], 0);
    if (base.status != FVM_OK || base.lines.size() != 3 || base.lines.front() != answer)
    {
        return false;
    }
    const size_t count = sizeof(Modes) / sizeof(*Modes);
    const size_t samples = 100;
    const size_t warmup = 5;
    const char *names[] = {"interpreter", "legacy", "register"};
    std::vector<double> times[count];
    Outcome last[count];
    for (size_t sample = 0; sample < samples + warmup; ++sample)
    {
        for (size_t turn = 0; turn < count; ++turn)
        {
            const size_t mode = (sample + turn) % count;
            double start, stop;
            if (!fvm_port_monotonic_ms(&start))
            {
                return false;
            }
            last[mode] = play(swf, Modes[mode], 0);
            if (!fvm_port_monotonic_ms(&stop) || !general_same_outcome(base, last[mode]))
            {
                return false;
            }
            if (sample >= warmup)
            {
                times[mode].push_back(stop - start);
            }
        }
    }
    for (size_t mode = 0; mode < count; ++mode)
    {
        std::sort(times[mode].begin(), times[mode].end());
        const double median = (times[mode][samples / 2 - 1] + times[mode][samples / 2]) / 2;
        std::printf("%s runs=%lu median=%.3f ms p95=%.3f ms work=%lu native=%lu regions=%lu\n",
            names[mode], static_cast<unsigned long>(samples), median, times[mode][(95 * samples - 1) / 100],
            last[mode].work, last[mode].native, last[mode].regions);
    }
    return true;
}


/* EN: Benchmark a counted method at each of two call sites.
 * RU: Измерить счётный метод в двух точках вызова. */
bool benchmark_sliced_callees()
{
    const Bytes run = sliced_counted_caller(false, true);
    const Bytes bump = sliced_counted_callee(true);
    return measure_sliced_calls(sliced_field_movie(SlicedLinearCall, false, 3, 2000, &run, false, &bump), "18030");
}
