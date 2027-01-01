/* Copyright (c) 2026 bhgv
 * EN: Check typed leaf calls and return joins in forward AVM2 regions.
 * RU: Проверить типизированные вызовы и слияние возвратов в прямых участках AVM2.
 */

enum ForwardShape
{
    NestedCalls,     /* Two caller branches and an embedded multi-exit callee. */
    SerialCalls,     /* A single explicit diamond containing the callee. */
    ReplaceReceiver, /* ABC reuses the typed receiver's local for a Boolean. */
    DependentPens    /* A second guarded property call consumes the first result before Graphics. */
};


/* EN: Save a comparison in slot and branch to the instruction past the bypass.
 * RU: Сохранить результат сравнения в slot и перейти за обходной Jump. */
size_t forward_condition(Bytes &code, unsigned char bound, unsigned char compare, unsigned char slot)
{
    const unsigned char predicate[] = {0xd2, 0x24, bound, compare, 0x63, slot, 0x62, slot};
    append(code, predicate);
    const size_t taken = branch(code, 0x11);
    const size_t bypass = branch(code, 0x10);
    link(code, taken, code.size());
    return bypass;
}


/* EN: Assign one typed call on each inner edge, or skip all calls on the outer edge.
 * RU: Присвоить результат вызова на каждой внутренней ветви или пропустить вызовы на внешней. */
Bytes forward_caller(ForwardShape shape)
{
    Bytes code;
    if (shape == DependentPens)
    {
        const unsigned char draw[] = {
            0x60, 10, 0x42, 0, 0x63, 5, 0x62, 5, 0x66, 11, 0x63, 4,
            0x62, 4, 0x24, 42, 0x4f, 12, 1, 0x62, 4, 0x24, 0, 0x24, 0,
            0xd1, 0xd1, 0xd2, 0x46, 7, 1, 0x46, 8, 1, 0x24, 5, 0x4f, 13, 4,
            0x62, 5, 0x66, 14, 0x48
        };
        append(code, draw);
        return code;
    }
    const size_t skip = forward_condition(code, 10, 0xaf, shape == ReplaceReceiver ? 1 : 3);
    const bool nested = shape != SerialCalls;
    const size_t other = nested ? forward_condition(code, 12, 0xae, 4) : 0;
    const unsigned char pick[] = {0xd1, 0xd2, 0x46, 8, 1, 0x63, 5};
    append(code, pick);
    if (nested)
    {
        const size_t join = branch(code, 0x10);
        link(code, other, code.size());
        const unsigned char straight[] = {0xd1, 0xd2, 0x46, 7, 1, 0x63, 5};
        append(code, straight);
        const size_t tail = branch(code, 0x10);
        link(code, tail, code.size());
        link(code, join, code.size());
    }
    const unsigned char step[] = {0x92, 5}; /* increment Number, including one above UINT32_MAX */
    append(code, step);
    const size_t join = branch(code, 0x10);
    link(code, skip, code.size());
    const unsigned char otherwise[] = {0x24, 9, 0x63, 5};
    append(code, otherwise);
    const size_t tail = branch(code, 0x10);
    link(code, tail, code.size());
    link(code, join, code.size());
    const unsigned char result[] = {0x62, 5, 0x48};
    append(code, result);
    return code;
}


/* EN: Build a class with numeric formals, a signed and unsigned result, and a guarded receiver.
 * RU: Собрать класс с числовыми параметрами, знаковым и беззнаковым возвратом и проверяемым получателем. */
Bytes forward_movie(ForwardShape shape, double value, bool null_receiver, unsigned long rounds,
                    bool mapped = false, size_t padding = 0)
{
    const unsigned char pools[] = {16, 0, 46, 0, 0, 0, 2};
    Bytes abc(pools, pools + sizeof(pools));
    number(abc, value);
    const char *names[] = {"Object", "Counter", "trace", "Number", "int", "uint", "straight", "pick", "run", "start"};
    const bool pen = shape == DependentPens;
    u30(abc, sizeof(names) / sizeof(*names) + 1 + mapped + (pen ? 6 : 0));
    for (size_t i = 0; i < sizeof(names) / sizeof(*names); ++i)
    {
        string(abc, names[i]);
    }
    if (mapped)
    {
        string(abc, "Counter.as");
    }
    if (pen)
    {
        const char *draw_names[] = {"Shape", "flash.display", "graphics", "beginFill", "drawRect", "width"};
        for (size_t i = 0; i < sizeof(draw_names) / sizeof(*draw_names); ++i)
        {
            string(abc, draw_names[i]);
        }
        const unsigned char spaces[] = {3, 0x16, 0, 0x16, 12, 1, 15};
        append(abc, spaces);
    }
    else
    {
        const unsigned char spaces[] = {2, 0x16, 0, 1, 10};
        append(abc, spaces);
    }
    for (unsigned char i = 1; i < 10; ++i)
    {
        const unsigned char qname[] = {7, 1, i};
        append(abc, qname);
    }
    if (pen)
    {
        const unsigned char draw_members[] = {7, 2, 11, 7, 1, 13, 7, 1, 14, 7, 1, 15, 7, 1, 16};
        append(abc, draw_members);
    }
    const unsigned char tables[] = {
        6, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
        1, 5, 5, 0, 0, 1, 6, 5, 0, 0, 2, 4, 2, 4, 0, 0,
        0, 1, 2, 1, 1, 0, 2, 3,
        7, 1, 0, 3, 8, 1, 0, 4, 9, 1, 0, 5,
        1, 0, 1, 0, 1, 2, 4, 1, 0,
        6
    };
    append(abc, tables);
    const unsigned char make[] = {0xd0, 0x30, 0xd0, 0x60, 1, 0x2a, 0x30, 0x58, 0, 0x1d, 0x68, 2,
                                  0x60, 2, 0x42, 0, 0xd5};
    Bytes entry(make, make + sizeof(make));
    const unsigned char call[] = {0xd1, static_cast<unsigned char>(null_receiver ? 0x20 : 0xd1), 0x2f, 1, 0x46, 9, 2};
    if (rounds)
    {
        append(entry, call);
        const unsigned char timing[] = {0x29, 0x5d, 3, 0x2c, 10, 0x4f, 3, 1, 0x24, 0, 0xd6};
        append(entry, timing);
        const size_t head = entry.size();
        append(entry, call);
        const unsigned char step[] = {0xd7, 0xc2, 2, 0xd2};
        append(entry, step);
        repeat(entry, head, rounds);
        const unsigned char trace[] = {0x5d, 3, 0xd3};
        append(entry, trace);
    }
    else
    {
        const unsigned char trace[] = {0x5d, 3};
        append(entry, trace);
        append(entry, call);
    }
    const unsigned char done[] = {0x4f, 3, 1, 0x47};
    append(entry, done);
    body(abc, 0, 4, rounds ? 4 : 2, 0, 2, &entry[0], entry.size());
    const unsigned char empty[] = {0x47};
    const unsigned char ctor[] = {0xd0, 0x49, 0, 0x47};
    const unsigned char straight[] = {0xd1, 0x24, 7, 0xaa, 0x48};
    const unsigned char pick[] = {0xd1, 0x24, 11, 0xaf, 0xd6, 0xd2, 0x11, 8, 0, 0,
        0xd1, 0x24, 3, 0xc7, 0x24, 2, 0xc5, 0x48, 0x24, 0xff, 0x48};
    Bytes routed;
    if (mapped)
    {
        const unsigned char line[] = {0xf1, 11, 0xf0, 41};
        append(routed, line);
    }
    routed.insert(routed.end(), padding, 0x02); /* Additional guest work with no side effects. */
    append(routed, pick);
    body(abc, 1, 0, 1, 2, 2, empty, sizeof(empty));
    body(abc, 2, 1, 1, 3, 3, ctor, sizeof(ctor));
    body(abc, 3, 2, 2, 3, 3, straight, sizeof(straight));
    body(abc, 4, 2, 3, 3, 3, &routed[0], routed.size());
    const Bytes code = forward_caller(shape);
    body(abc, 5, pen ? 6 : 2, 6, 3, 3, &code[0], code.size());
    return movie(abc, 0, false, 10);
}


/* EN: Check real results, exact budget cutoffs and one native region without a callee entry.
 * RU: Проверить результаты, точные остановки по бюджету и один машинный участок без входа во встроенный метод. */
bool verify_forward_calls(ForwardShape shape, double value, bool null_receiver, const char *answer, bool require)
{
    const Bytes swf = forward_movie(shape, value, null_receiver, 0);
    const Outcome base = play(swf, Modes[0], 0);
    const FVM_Result expected = answer ? FVM_OK : shape == ReplaceReceiver ? FVM_ERROR : FVM_EXCEPTION;
    if (!base.work || base.status != expected || (answer && base.lines != std::vector<std::string>(1, answer)))
    {
        std::fprintf(stderr, "forward %d value %.2f null %d status %d error %.0f output %s\n",
            shape, value, null_receiver, base.status, base.error, base.lines.empty() ? "" : base.lines.front().c_str());
        return false;
    }
    for (unsigned long cutoff = 0; cutoff <= base.work; ++cutoff)
    {
        const Outcome ref = cutoff ? play(swf, Modes[0], cutoff) : base;
        for (size_t mode = 1; mode < sizeof(Modes) / sizeof(*Modes); ++mode)
        {
            const Outcome out = play(swf, Modes[mode], cutoff);
            /* The script, class initializer, constructor, and caller enter normally. */
            const bool inlined = out.regions >= 1 && out.native - out.regions == 4 &&
                (shape == DependentPens || out.regions == 1);
            if (out.status != ref.status || out.work != ref.work || out.lines != ref.lines || out.error != ref.error ||
                (require && !cutoff && mode == 2 && !inlined))
            {
                std::fprintf(stderr, "forward %d value %.2f limit %lu mode %d work %lu/%lu status %d/%d native %lu regions %lu\n",
                    shape, value, cutoff, Modes[mode], out.work, ref.work, out.status, ref.status, out.native, out.regions);
                return false;
            }
        }
    }
    return true;
}


/* EN: Stop inside the callee and inspect the actual coerced parameter.
 * RU: Остановиться внутри вызываемого метода и прочитать приведённый параметр. */
FVM_Result forward_stop(FVM_Context *context, const FVM_DebugBreakpoint *point, void *data)
{
    FVM_Value argument;
    if (point->line != 41 || std::strcmp(point->function, "abc#4") ||
        fvm_crash_register(context, 0, 1, &argument) != FVM_OK ||
        argument.type != FVM_VALUE_NUMBER || argument.number != 11)
    {
        return FVM_ERROR;
    }
    ++*static_cast<unsigned int *>(data);
    return FVM_OK;
}


/* EN: Bind the breakpoint before playback creates the first frames.
 * RU: Установить точку останова до создания кадров в проигрывателе. */
FVM_Result install_forward_stop(FVM_Context *context, void *data)
{
    const FVM_Result ready = fvm_debug_set_breakpoint_handler(context, forward_stop, data);
    return ready == FVM_OK ? fvm_debug_set_abc_source_breakpoint(context, "Counter.as", 41, 1) : ready;
}


/* EN: Verify that an attached source debugger still enters and stops in the callee in all modes.
 * RU: Проверить вход и остановку в вызываемом методе при подключённом отладчике во всех режимах. */
bool verify_forward_source_stop()
{
    const Bytes swf = forward_movie(NestedCalls, 11.75, false, 0, true);
    const Outcome base = play(swf, Modes[0], 0);
    for (size_t i = 0; i < sizeof(Modes) / sizeof(*Modes); ++i)
    {
        unsigned int stops = 0;
        const Outcome out = play(swf, Modes[i], 0, install_forward_stop, &stops);
        if (stops != 1 || out.status != FVM_OK || out.work != base.work || out.lines != base.lines)
        {
            std::fprintf(stderr, "forward breakpoint mode %d stops %u status %d work %lu/%lu\n",
                Modes[i], stops, out.status, out.work, base.work);
            return false;
        }
    }
    return true;
}


/* EN: Admit exactly one quantum of work and split a region above it.
 * RU: Допустить ровно один квант работы и разбить участок при превышении. */
bool verify_forward_work_cap(bool require)
{
    const size_t path_work = 24; /* Six ABC instructions per caller branch/body and callee branch/body. */
    for (size_t excess = 0; excess < 2; ++excess)
    {
        const Bytes swf = forward_movie(SerialCalls, 11.75, false, 0, false,
            FVM_AVM2_REGISTER_POLL_WORK - path_work + excess);
        const Outcome base = play(swf, Modes[0], 0);
        const Outcome native = play(swf, Modes[2], 0);
        const bool inlined = native.regions == 1 && native.native - native.regions == 4;
        if (base.status != FVM_OK || base.lines != std::vector<std::string>(1, "36") ||
            native.status != base.status || native.work != base.work || native.lines != base.lines ||
            (require && inlined != (excess == 0)))
        {
            std::fprintf(stderr, "forward work cap excess %lu status %d/%d work %lu/%lu native %lu regions %lu\n",
                static_cast<unsigned long>(excess), base.status, native.status, base.work, native.work, native.native, native.regions);
            return false;
        }
    }
    return true;
}
