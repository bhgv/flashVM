/* Copyright (c) 2027 bhgv
 * EN: Check complete numeric AVM2 methods across proved and rejected loops.
 * RU: Проверить полные числовые методы AVM2 с доказанными и отклонёнными циклами.
 */


/* EN: Select the counted kernel or an input change that defeats its proof.
 * RU: Выбрать счётный цикл либо изменение входа, которое нарушает доказательство. */
enum ReturnLoop
{
    ReturnUp,          /* Ascending bottom test with Number endpoints. */
    ReturnTop,         /* Ascending top test, including no body visits. */
    ReturnDown,        /* Positive input and decrement to zero. */
    ReturnThrough,     /* Inclusive signed upper bound. */
    ReturnFixed,       /* Fixed 12 visits with no runtime count expression. */
    ReturnTwoLoops,    /* Two disjoint ascending counts in one method. */
    ReturnCompilerTop, /* Compiler-style header test, copies and an unconditional latch. */
    ReturnMovingLimit  /* A changing upper bound requires the ordinary loop. */
};


/* EN: Match the compiler's forward test, its Boolean temporary and a copied numeric update.
 * RU: Воспроизвести прямую проверку компилятора, временный Boolean и числовой шаг с копиями. */
void counted_header_loop(Bytes &code)
{
    const unsigned char limit[] = {0xd2, 0x63, 6};
    append(code, limit);
    const size_t head = code.size();
    const unsigned char test[] = {0xd3, 0x62, 6, 0xad, 0x63, 5, 0x62, 5};
    append(code, test);
    const size_t body = branch(code, 0x11);
    const size_t done = branch(code, 0x10);
    link(code, body, code.size());
    const unsigned char visit[] = {0x62, 4, 0x24, 1, 0xc5, 0x63, 4, 0xd3, 0x63, 7,
        0x62, 7, 0x24, 1, 0xa0, 0x73, 0xd7};
    append(code, visit);
    link(code, branch(code, 0x10), head);
    link(code, done, code.size());
}


/* EN: Append one complete count and retain its total in local four.
 * RU: Добавить один полный цикл и сохранить сумму в четвёртом слоте. */
void counted_return_loop(Bytes &code, ReturnLoop shape)
{
    const unsigned char initial[] = {0xd1, 0xd7};
    const unsigned char fixed[] = {0x24, 0, 0xd7};
    if (shape == ReturnFixed)
    {
        append(code, fixed);
    }
    else
    {
        append(code, initial);
    }
    if (shape == ReturnCompilerTop)
    {
        counted_header_loop(code);
        return;
    }
    const size_t top = shape == ReturnTop ? branch(code, 0x10) : 0;
    const size_t head = code.size();
    const unsigned char visit[] = {0x62, 4, 0x24, 1, 0xc5, 0x63, 4};
    append(code, visit);
    if (shape == ReturnMovingLimit)
    {
        const unsigned char change[] = {0x94, 2};
        append(code, change);
    }
    const unsigned char step[] = {static_cast<unsigned char>(shape == ReturnDown ? 0x94 : 0x92), 3};
    append(code, step);
    if (top)
    {
        link(code, top, code.size());
    }
    code.push_back(0xd3);
    unsigned char test = 0x11;
    if (shape != ReturnDown)
    {
        if (shape == ReturnFixed)
        {
            const unsigned char bound[] = {0x24, 12};
            append(code, bound);
        }
        else
        {
            code.push_back(0xd2);
        }
        if (shape == ReturnTop)
        {
            code.push_back(0xad); /* LessThan followed by IfTrue. */
        }
        else
        {
            test = shape == ReturnThrough ? 0x16 : 0x15;
        }
    }
    link(code, branch(code, test), head);
}


/* EN: Build a warmed benchmark or a single call with optional source and tail work.
 * RU: Собрать прогретый замер или одиночный вызов с необязательной меткой и работой в хвосте. */
Bytes counted_return_movie(ReturnLoop shape, double initial, double limit, unsigned long rounds,
                           bool mapped = false, bool extra_work = false)
{
    const unsigned char pools[] = {16, 0, 46, 0, 0, 0, 3};
    Bytes abc(pools, pools + sizeof(pools));
    number(abc, initial);
    number(abc, limit);
    const unsigned char string_count = 5;
    abc.push_back(string_count);
    string(abc, "trace");
    string(abc, "Number");
    string(abc, "start");
    string(abc, "CountedReturn.as");
    const unsigned char tables[] = {2, 0x16, 0, 0, 3, 7, 1, 1, 7, 1, 2,
        2, 0, 0, 0, 0, 2, 2, 2, 2, 0, 0, 0, 0, 1, 0, 0, 2};
    append(abc, tables);
    const unsigned char scope[] = {0xd0, 0x30};
    Bytes entry(scope, scope + sizeof(scope));
    const unsigned char call[] = {0xd0, 0x2f, 1, 0x2f, 2, 0x44, 1, 2};
    if (rounds)
    {
        append(entry, call);
        const unsigned char timing[] = {0x29, 0x5d, 1, 0x2c, 3, 0x4f, 1, 1, 0x24, 0, 0xd5};
        append(entry, timing);
        const size_t head = entry.size();
        append(entry, call);
        const unsigned char store[] = {0xd6, 0xc2, 1, 0xd1};
        append(entry, store);
        repeat(entry, head, rounds);
        const unsigned char trace[] = {0x5d, 1, 0xd2};
        append(entry, trace);
    }
    else
    {
        const unsigned char trace[] = {0x5d, 1};
        append(entry, trace);
        append(entry, call);
    }
    const unsigned char end[] = {0x4f, 1, 1, 0x47};
    append(entry, end);
    body(abc, 0, 4, rounds ? 3 : 1, 0, 1, &entry[0], entry.size());

    Bytes code(scope, scope + sizeof(scope));
    const unsigned char prepare[] = {0x24, 0, 0x63, 4, 0x02, 0x02};
    append(code, prepare);
    counted_return_loop(code, shape);
    if (shape == ReturnTwoLoops)
    {
        counted_return_loop(code, shape);
    }
    if (mapped)
    {
        const unsigned char mark[] = {0xf1, 4, 0xf0, 23};
        append(code, mark);
    }
    if (extra_work)
    {
        code.push_back(0x02);
    }
    const unsigned char result[] = {0x62, 4, 0x48};
    append(code, result);
    body(abc, 1, 2, shape == ReturnCompilerTop ? 8 : 5, 0, 1, &code[0], code.size());
    return movie(abc, 0);
}


/* EN: Compare observable outcomes against interpretation at each requested cutoff.
 * RU: Сверить наблюдаемый результат с интерпретатором на каждом заданном лимите. */
bool verify_counted_return(ReturnLoop shape, double initial, double limit, const char *answer,
                           bool require, bool fast, bool every_cutoff = false, bool extra_work = false)
{
    const Bytes swf = counted_return_movie(shape, initial, limit, 0, false, extra_work);
    const Outcome base = play(swf, Modes[0], 0);
    if (base.status != FVM_OK || base.lines != std::vector<std::string>(1, answer))
    {
        std::fprintf(stderr, "counted return shape %d status %d, expected %s, output %s\n", shape, base.status,
            answer, base.lines.empty() ? "" : base.lines.front().c_str());
        return false;
    }
    const unsigned long cutoffs = every_cutoff ? base.work : 0;
    for (unsigned long cutoff = 0; cutoff <= cutoffs; ++cutoff)
    {
        const Outcome ref = cutoff ? play(swf, Modes[0], cutoff) : base;
        for (size_t mode = 1; mode < sizeof(Modes) / sizeof(*Modes); ++mode)
        {
            const Outcome out = play(swf, Modes[mode], cutoff);
            if (out.status != ref.status || out.work != ref.work || out.lines != ref.lines || out.error != ref.error ||
                (require && !cutoff && mode == 2 && out.regions != static_cast<unsigned long>(fast)))
            {
                std::fprintf(stderr, "counted return shape %d cutoff %lu mode %d work %lu/%lu status %d/%d regions %lu\n",
                    shape, cutoff, Modes[mode], out.work, ref.work, out.status, ref.status, out.regions);
                return false;
            }
        }
    }
    return true;
}


/* EN: See both loop-carried locals in the real frame on the source return line.
 * RU: Прочитать обе переносимые локальные из исходного кадра на строке возврата. */
FVM_Result counted_return_stop(FVM_Context *context, const FVM_DebugBreakpoint *point, void *data)
{
    FVM_Value counter, total;
    if (point->line != 23 || fvm_crash_register(context, 0, 3, &counter) != FVM_OK ||
        counter.type != FVM_VALUE_NUMBER || counter.number != 4 ||
        fvm_crash_register(context, 0, 4, &total) != FVM_OK || total.type != FVM_VALUE_NUMBER || total.number != 7)
    {
        return FVM_ERROR;
    }
    ++*static_cast<unsigned int *>(data);
    return FVM_OK;
}


/* EN: Attach a breakpoint at the source line returning the counted result.
 * RU: Установить точку останова на строке возврата вычисленной суммы. */
FVM_Result install_counted_return_stop(FVM_Context *context, void *data)
{
    const FVM_Result ready = fvm_debug_set_breakpoint_handler(context, counted_return_stop, data);
    return ready == FVM_OK ? fvm_debug_set_abc_source_breakpoint(context, "CountedReturn.as", 23, 1) : ready;
}


/* EN: Verify exact counts, guards, the 4096-work boundary and source visibility.
 * RU: Проверить точные счётчики, отказы проверок, границу 4096 команд и видимость исходного кадра. */
bool verify_counted_returns(bool require)
{
    const int32_t maximum = std::numeric_limits<int32_t>::max();
    if (!verify_counted_return(ReturnUp, -3, 4, "7", require, true) ||
        !verify_counted_return(ReturnTop, -3, 4, "7", require, true, true) ||
        !verify_counted_return(ReturnTop, 7, 4, "0", require, true) ||
        !verify_counted_return(ReturnDown, 6, 0, "6", require, true) ||
        !verify_counted_return(ReturnFixed, 0, 0, "12", require, true) ||
        !verify_counted_return(ReturnTwoLoops, -3, 4, "14", require, true) ||
        !verify_counted_return(ReturnCompilerTop, -3, 4, "7", require, true, true) ||
        !verify_counted_return(ReturnCompilerTop, 7, 4, "0", require, true) ||
        !verify_counted_return(ReturnUp, 0.5, 4, "4", require, false) ||
        !verify_counted_return(ReturnCompilerTop, 0, 4.5, "5", require, false) ||
        !verify_counted_return(ReturnMovingLimit, 0, 8, "4", require, false) ||
        !verify_counted_return(ReturnThrough, maximum - 1, maximum, "2", require, false) ||
        !verify_counted_return(ReturnUp, 0, 511, "511", require, true, false) ||
        !verify_counted_return(ReturnUp, 0, 511, "511", require, false, false, true))
    {
        return false;
    }
    const Bytes swf = counted_return_movie(ReturnTop, -3, 4, 0, true);
    const Outcome base = play(swf, Modes[0], 0);
    for (size_t i = 0; i < sizeof(Modes) / sizeof(*Modes); ++i)
    {
        unsigned int stops = 0;
        const Outcome out = play(swf, Modes[i], 0, install_counted_return_stop, &stops);
        if (stops != 1 || out.status != FVM_OK || out.work != base.work || out.lines != base.lines || out.regions)
        {
            std::fprintf(stderr, "counted return breakpoint mode %d stops %u status %d work %lu/%lu regions %lu\n",
                Modes[i], stops, out.status, out.work, base.work, out.regions);
            return false;
        }
    }
    return true;
}
