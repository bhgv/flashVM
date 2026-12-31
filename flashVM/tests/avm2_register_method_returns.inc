/* Copyright (c) 2026 bhgv
 * EN: Check complete numeric AVM2 returns and source observability across the native epilogue.
 * RU: Проверить полные числовые возвраты AVM2 и видимость исходного кода на выходе из машинного участка.
 */


/* EN: Build a method with two short return paths and optional marks in the negative arm.
 * RU: Собрать метод с двумя короткими путями возврата и необязательной меткой в отрицательной ветви. */
Bytes method_return_movie(unsigned char result, signed char argument, bool mapped, size_t padding = 0)
{
    const unsigned char pools[] = {16, 0, 46, 0, 0, 0, 0, 6};
    Bytes abc(pools, pools + sizeof(pools));
    string(abc, "trace");
    string(abc, "int");
    string(abc, "uint");
    string(abc, "void");
    string(abc, "ReturnKernel.as");
    const unsigned char spaces[] = {2, 0x16, 0, 0, 5};
    append(abc, spaces);
    for (unsigned char i = 1; i < 5; ++i)
    {
        const unsigned char name[] = {7, 1, i};
        append(abc, name);
    }
    const unsigned char methods[] = {2, 0, 0, 0, 0, 1, result, 2, 0, 0, 0, 0, 1, 0, 0, 2};
    append(abc, methods);
    const unsigned char entry[] = {0xd0, 0x30, 0x5d, 1, 0xd0, 0x24, static_cast<unsigned char>(argument),
        0x44, 1, 1, 0x4f, 1, 1, 0x47};
    body(abc, 0, 3, 1, 0, 1, entry, sizeof(entry));

    const unsigned char test[] = {0xd1, 0x24, 0};
    Bytes code(test, test + sizeof(test));
    const size_t taken = branch(code, 0x15);
    const bool bare = result == 4;
    const unsigned char increment[] = {0xc2, 1};
    append(code, increment);
    if (!bare)
    {
        code.push_back(0xd1);
    }
    code.push_back(bare ? 0x47 : 0x48);
    code.insert(code.end(), padding, 0x02); /* Unreachable Nops between the two return paths. */
    link(code, taken, code.size());
    const unsigned char decrement[] = {0xc3, 1};
    append(code, decrement);
    if (!bare)
    {
        code.push_back(0xd1);
    }
    if (mapped)
    {
        const unsigned char line[] = {0xf1, 5, 0xf0, 39};
        append(code, line);
    }
    code.push_back(bare ? 0x47 : 0x48);
    body(abc, 1, 2, 2, 0, 0, &code[0], code.size());
    return movie(abc, 0);
}


/* EN: Check the updated signed local at the return line in the original activation.
 * RU: Проверить обновлённую знаковую локальную на строке возврата в исходной активации. */
FVM_Result method_return_stop(FVM_Context *context, const FVM_DebugBreakpoint *point, void *data)
{
    FVM_Value argument;
    if (point->line != 39 || fvm_crash_register(context, 0, 1, &argument) != FVM_OK ||
        argument.type != FVM_VALUE_NUMBER || argument.number != -6)
    {
        return FVM_ERROR;
    }
    ++*static_cast<unsigned int *>(data);
    return FVM_OK;
}


/* EN: Attach a source breakpoint before the returning method starts.
 * RU: Установить точку останова до запуска возвращающего метода. */
FVM_Result install_method_return_stop(FVM_Context *context, void *data)
{
    const FVM_Result ready = fvm_debug_set_breakpoint_handler(context, method_return_stop, data);
    return ready == FVM_OK ? fvm_debug_set_abc_source_breakpoint(context, "ReturnKernel.as", 39, 1) : ready;
}


/* EN: Require parity at every cutoff and one native region spanning a return path.
 * RU: Проверить точный результат на каждом лимите и один машинный участок с возвратом. */
bool verify_method_return(unsigned char type, signed char value, const char *answer, bool require)
{
    const Bytes swf = method_return_movie(type, value, false);
    const Outcome base = play(swf, Modes[0], 0);
    if (base.status != FVM_OK || base.lines != std::vector<std::string>(1, answer))
    {
        std::fprintf(stderr, "method return type %u arg %d status %d work %lu output %s\n", type,
            value, base.status, base.work, base.lines.empty() ? "" : base.lines.front().c_str());
        return false;
    }
    for (unsigned long cutoff = 0; cutoff <= base.work; ++cutoff)
    {
        const Outcome ref = cutoff ? play(swf, Modes[0], cutoff) : base;
        for (size_t mode = 1; mode < sizeof(Modes) / sizeof(*Modes); ++mode)
        {
            const Outcome out = play(swf, Modes[mode], cutoff);
            if (out.status != ref.status || out.work != ref.work || out.lines != ref.lines ||
                (require && !cutoff && mode == 2 && (out.regions != 1 || out.native != 3)))
            {
                std::fprintf(stderr, "method return type %u arg %d cutoff %lu mode %d work %lu/%lu status %d/%d native %lu regions %lu\n",
                    type, value, cutoff, Modes[mode], out.work, ref.work, out.status, ref.status, out.native, out.regions);
                return false;
            }
        }
    }
    return true;
}


/* EN: Check both branches, signed and unsigned result conversion, bare return and source stops.
 * RU: Проверить обе ветви, знаковый и беззнаковый результат, пустой возврат и остановки по исходнику. */
bool verify_method_returns(bool require)
{
    if (!verify_method_return(2, 5, "6", require) || !verify_method_return(2, -5, "-6", require) ||
        !verify_method_return(3, -1, "4294967294", require) || !verify_method_return(4, -5, "undefined", require))
    {
        return false;
    }
    const Bytes swf = method_return_movie(2, -5, true);
    const Outcome base = play(swf, Modes[0], 0);
    for (size_t i = 0; i < sizeof(Modes) / sizeof(*Modes); ++i)
    {
        unsigned int stops = 0;
        const Outcome out = play(swf, Modes[i], 0, install_method_return_stop, &stops);
        if (stops != 1 || out.status != FVM_OK || out.lines != base.lines || out.work != base.work || out.regions)
        {
            std::fprintf(stderr, "method return breakpoint mode %d stops %u status %d work %lu/%lu regions %lu\n",
                Modes[i], stops, out.status, out.work, base.work, out.regions);
            return false;
        }
    }
    return true;
}


/* EN: Require native entry at the body-size limit and ordinary dispatch one instruction above it.
 * RU: Проверить машинный вход на предельной длине тела и штатное выполнение на одну команду выше. */
bool verify_method_return_limit(bool require)
{
    const size_t body = 9; /* Three branch instructions and three in each return arm. */
    for (size_t excess = 0; excess < 2; ++excess)
    {
        const Bytes swf = method_return_movie(2, -5, false, FVM_AVM2_REGISTER_POLL_WORK - body + excess);
        const Outcome base = play(swf, Modes[0], 0);
        const Outcome native = play(swf, Modes[2], 0);
        if (base.status != FVM_OK || base.lines != std::vector<std::string>(1, "-6") ||
            native.status != base.status || native.lines != base.lines || native.work != base.work ||
            (require && native.regions != 1 - excess))
        {
            std::fprintf(stderr, "method return body excess %lu status %d/%d work %lu/%lu regions %lu\n",
                static_cast<unsigned long>(excess), base.status, native.status, base.work, native.work, native.regions);
            return false;
        }
    }
    return true;
}
