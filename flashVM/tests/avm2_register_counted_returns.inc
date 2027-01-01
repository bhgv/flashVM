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
    ReturnCompilerExit, /* A return, break, or continue inside a top-tested body. */
    ReturnMovingLimit  /* A changing upper bound uses a sliced returning region. */
};


/* EN: Match the compiler's forward test, its Boolean temporary and a copied numeric update.
 * RU: Воспроизвести прямую проверку компилятора, временный Boolean и числовой шаг с копиями. */
void counted_header_loop(Bytes &code, bool exits, bool mapped, size_t exit_padding)
{
    const unsigned char limit[] = {0xd2, 0x63, 6};
    append(code, limit);
    const size_t head = code.size();
    const unsigned char test[] = {0xd3, 0x62, 6, 0xad, 0x63, 5, 0x62, 5};
    append(code, test);
    const size_t body = branch(code, 0x11);
    const size_t done = branch(code, 0x10);
    link(code, body, code.size());
    size_t stop = 0, skip = 0;
    if (exits)
    {
        const unsigned char test_return[] = {0xd3, 0x24, 2};
        append(code, test_return);
        const size_t keep_going = branch(code, 0x14);
        code.insert(code.end(), exit_padding, 0x02);
        if (mapped)
        {
            const unsigned char mark[] = {0xf1, 4, 0xf0, 34};
            append(code, mark);
        }
        const unsigned char early[] = {0x62, 4, 0x24, 7, 0xc5, 0x48};
        append(code, early);
        link(code, keep_going, code.size());
        const unsigned char test_break[] = {0xd3, 0x24, 3};
        append(code, test_break);
        stop = branch(code, 0x13);
        const unsigned char test_continue[] = {0xd3, 0x24, 1};
        append(code, test_continue);
        skip = branch(code, 0x13);
    }
    const unsigned char visit[] = {0x62, 4, 0x24, 1, 0xc5, 0x63, 4};
    append(code, visit);
    if (exits)
    {
        link(code, skip, code.size());
    }
    const unsigned char update[] = {0xd3, 0x63, 7, 0x62, 7, 0x24, 1, 0xa0, 0x73, 0xd7};
    append(code, update);
    link(code, branch(code, 0x10), head);
    link(code, done, code.size());
    if (exits)
    {
        link(code, stop, code.size());
    }
}


/* EN: Append one complete count and retain its total in local four.
 * RU: Добавить один полный цикл и сохранить сумму в четвёртом слоте. */
void counted_return_loop(Bytes &code, ReturnLoop shape, bool mapped, size_t exit_padding)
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
    if (shape == ReturnCompilerTop || shape == ReturnCompilerExit)
    {
        counted_header_loop(code, shape == ReturnCompilerExit, mapped, exit_padding);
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
                           bool mapped = false, bool extra_work = false, size_t exit_padding = 0)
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
    counted_return_loop(code, shape, mapped, exit_padding);
    if (shape == ReturnTwoLoops)
    {
        counted_return_loop(code, shape, mapped, exit_padding);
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
    const bool compiler_locals = shape == ReturnCompilerTop || shape == ReturnCompilerExit;
    body(abc, 1, 2, compiler_locals ? 8 : 5, 0, 1, &code[0], code.size());
    return movie(abc, 0);
}


/* EN: Compare observable outcomes against interpretation at each requested cutoff.
 * RU: Сверить наблюдаемый результат с интерпретатором на каждом заданном лимите. */
bool verify_counted_return(ReturnLoop shape, double initial, double limit, const char *answer,
                           bool require, unsigned long expected_regions, bool every_cutoff = false, bool extra_work = false,
                           size_t exit_padding = 0)
{
    const Bytes swf = counted_return_movie(shape, initial, limit, 0, false, extra_work, exit_padding);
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
                (require && !cutoff && mode == 2 && out.regions != expected_regions))
            {
                std::fprintf(stderr, "counted return shape %d cutoff %lu mode %d work %lu/%lu status %d/%d regions %lu\n",
                    shape, cutoff, Modes[mode], out.work, ref.work, out.status, ref.status, out.regions);
                return false;
            }
        }
    }
    return true;
}


/* EN: Expected source stop and its original activation values.
 * RU: Ожидаемая остановка и значения её исходного кадра. */
struct CountedReturnStop
{
    unsigned int line;  /* Source return line to stop at. */
    double counter;     /* Current induction value in local three. */
    double total;       /* Current accumulator in local four. */
    unsigned int hits;  /* Stops observed by the callback. */
};


/* EN: See both loop-carried locals in the real frame on the source return line.
 * RU: Прочитать обе переносимые локальные из исходного кадра на строке возврата. */
FVM_Result counted_return_stop(FVM_Context *context, const FVM_DebugBreakpoint *point, void *data)
{
    FVM_Value counter, total;
    CountedReturnStop &stop = *static_cast<CountedReturnStop *>(data);
    if (point->line != stop.line || fvm_crash_register(context, 0, 3, &counter) != FVM_OK ||
        counter.type != FVM_VALUE_NUMBER || counter.number != stop.counter ||
        fvm_crash_register(context, 0, 4, &total) != FVM_OK || total.type != FVM_VALUE_NUMBER || total.number != stop.total)
    {
        return FVM_ERROR;
    }
    ++stop.hits;
    return FVM_OK;
}


/* EN: Attach a breakpoint at the source line returning the counted result.
 * RU: Установить точку останова на строке возврата вычисленной суммы. */
FVM_Result install_counted_return_stop(FVM_Context *context, void *data)
{
    const FVM_Result ready = fvm_debug_set_breakpoint_handler(context, counted_return_stop, data);
    const CountedReturnStop &stop = *static_cast<CountedReturnStop *>(data);
    return ready == FVM_OK ? fvm_debug_set_abc_source_breakpoint(context, "CountedReturn.as", stop.line, 1) : ready;
}


/* EN: Require an observable original frame at either the early or the ordinary return.
 * RU: Проверить видимость исходного кадра при раннем или обычном возврате. */
bool verify_counted_return_stop(const Bytes &swf, CountedReturnStop stop)
{
    const Outcome base = play(swf, Modes[0], 0);
    for (size_t i = 0; i < sizeof(Modes) / sizeof(*Modes); ++i)
    {
        stop.hits = 0;
        const Outcome out = play(swf, Modes[i], 0, install_counted_return_stop, &stop);
        if (stop.hits != 1 || out.status != FVM_OK || out.work != base.work || out.lines != base.lines || out.regions)
        {
            std::fprintf(stderr, "counted return breakpoint mode %d stops %u status %d work %lu/%lu regions %lu\n",
                Modes[i], stop.hits, out.status, out.work, base.work, out.regions);
            return false;
        }
    }
    return true;
}


/* EN: Verify exact counts, guards, the 4096-work boundary and source visibility.
 * RU: Проверить точные счётчики, отказы проверок, границу 4096 команд и видимость исходного кадра. */
bool verify_counted_returns(bool require)
{
    const int32_t maximum = std::numeric_limits<int32_t>::max();
    const size_t padded_exit = FVM_AVM2_REGISTER_POLL_WORK - 96; /* Leave room for setup, tests and the return. */
    const size_t edge_exit = FVM_AVM2_REGISTER_POLL_WORK - 48; /* Setup, longest repeat and final early return. */
    if (!verify_counted_return(ReturnUp, -3, 4, "7", require, 1) ||
        !verify_counted_return(ReturnTop, -3, 4, "7", require, 1, true) ||
        !verify_counted_return(ReturnTop, 7, 4, "0", require, 1) ||
        !verify_counted_return(ReturnDown, 6, 0, "6", require, 1) ||
        !verify_counted_return(ReturnFixed, 0, 0, "12", require, 1) ||
        !verify_counted_return(ReturnTwoLoops, -3, 4, "14", require, 1) ||
        !verify_counted_return(ReturnCompilerTop, -3, 4, "7", require, 1, true) ||
        !verify_counted_return(ReturnCompilerTop, 7, 4, "0", require, 1) ||
        !verify_counted_return(ReturnUp, 0.5, 4, "4", require, 0) ||
        /* EN: A fractional limit rejects the integer loop. The comparison still has one native entry.
         * RU: Дробная граница исключает целочисленный цикл. Остаётся один вход в машинное сравнение. */
        !verify_counted_return(ReturnCompilerTop, 0, 4.5, "5", require, 1, true) ||
        !verify_counted_return(ReturnMovingLimit, 0, 8, "4", require, 1) ||
        !verify_counted_return(ReturnThrough, maximum - 1, maximum, "2", require, 0) ||
        !verify_counted_return(ReturnUp, 0, 511, "511", require, 1, false) ||
        !verify_counted_return(ReturnUp, 0, 511, "511", require, 0, false, true) ||
        !verify_counted_return(ReturnCompilerExit, 0, 6, "8", require, 1, true, false, 48) ||
        !verify_counted_return(ReturnCompilerExit, 3, 6, "0", require, 1) ||
        !verify_counted_return(ReturnCompilerExit, 4, 6, "2", require, 1) ||
        !verify_counted_return(ReturnCompilerExit, 7, 6, "0", require, 1, false, false, padded_exit) ||
        !verify_counted_return(ReturnCompilerExit, 2, 3, "7", require, 1, false, false, padded_exit) ||
        !verify_counted_return(ReturnCompilerExit, 1, 3, "7", require, 1, false, false, edge_exit) ||
        /* EN: Above the whole-loop bound the shorter comparisons still enter machine code.
         * RU: За границей целого цикла короткие сравнения по-прежнему входят в машинный код. */
        !verify_counted_return(ReturnCompilerExit, 1, 3, "7", require, 5, false, false, edge_exit + 1) ||
        !verify_counted_return(ReturnCompilerExit, 0, 600, "8", require, 8))
    {
        return false;
    }
    const CountedReturnStop ordinary = {23, 4, 7, 0};
    const CountedReturnStop early = {34, 2, 1, 0};
    return verify_counted_return_stop(counted_return_movie(ReturnTop, -3, 4, 0, true), ordinary) &&
        verify_counted_return_stop(counted_return_movie(ReturnCompilerExit, 0, 6, 0, true), early);
}
