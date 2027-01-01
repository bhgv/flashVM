/* Copyright (c) 2027 bhgv
 * EN: Exercise method results, runtime names and computed pens on real ABC.
 * RU: Проверить результаты методов, динамические имена и вычисляемые перья на ABC.
 */


enum InvokeCase
{
    InvokeWidth,       /* Return 12, then multiply by two and compute the height. */
    InvokeString,      /* Return a string and coerce through the original handler. */
    InvokeLateMiss,    /* The last argument fails its numeric guard. */
    InvokeReceiver,    /* Return the Graphics object from a static helper. */
    InvokeField,       /* Borrow the pen from a named property. */
    InvokeKey,         /* Read the pen via a runtime string key. */
    InvokeStatic,      /* Three contiguous arguments, receiver aliases destination. */
    InvokeBranch,      /* Consume the return directly in a taken conditional. */
    InvokeNamed,       /* Method with a fixed QName. */
    InvokeLate,        /* Method with a runtime string key. */
    InvokeFalse,       /* Consume the return on the other edge. */
    InvokeThrow,       /* Catch only the throwing callstatic instruction. */
    InvokeLoopDraw,    /* Unproved loop with an early numeric return used as width. */
    InvokeLoopLocal,   /* Ordinary loop exit with a local as the consumer. */
    InvokeLoopChain,   /* Loop and nested numerical helper share one entry. */
    InvokeLoopBudget,  /* A pure loop exhausts its slice and replays unchanged. */
    InvokeLoopNaN,     /* The NaN comparison takes the unordered branch. */
    InvokeDependentDraw,  /* Two dependent calls in width and an independent call in height. */
    InvokeDependentLocal, /* Numeric expression of several calls saved directly to a local. */
    InvokeDependentGuard, /* A string in a later argument forces original coercion. */
    InvokeStoredLocal,  /* Three adjacent calls joined by numeric local assignments. */
    InvokeStoredDraw,   /* Local writes before acquiring the Graphics receiver. */
    InvokeStoredBranch, /* Ordered comparison after scalar assignments and another call. */
    InvokeStoredNaN,    /* Unordered branch verifies numeric condition flags. */
    InvokeStoredGuard,  /* A failing late type check leaves early assignments uncommitted. */
    InvokeCount,        /* End of the earlier dependent expression cases. */
    InvokeForwardZero = InvokeCount, /* First round takes the fallthrough arm. */
    InvokeForwardOne,   /* First round keeps the previous value of slot 9. */
    InvokeForwardNaN,   /* Unordered branch joins the same numeric local. */
    InvokeForwardMiss,  /* The post-join call uses a rooted string numerically. */
    InvokeResumePaths,  /* A long chain of alternating diamonds carries a fractional sum. */
    InvokeResumeNaN     /* An unordered branch skips the optional local store in every diamond. */
};


#include "avm2_register_invoke_loop.inc"
#include "avm2_register_invoke_chain.inc"
#include "avm2_register_invoke_paths.inc"


/* EN: Use the same caller in timing and differential checks. When observe_call
 * is set the helper prints 77, allowing the test to detect duplicate calls.
 * RU: Общий вызывающий код для проверки и замеров. При observe_call помощник
 * выводит 77, чтобы тест заметил повторный вызов после выхода из участка. */
Bytes invoke_movie(InvokeCase test, unsigned long rounds, bool observe_call, bool mapped = false)
{
    const unsigned char version[] = {16, 0, 46, 0, 0, 0, 0};
    Bytes abc(version, version + sizeof(version));
    const char *names[] = {"trace", "Shape", "graphics", "flash.display", "start",
        "drawRect", "width", "24", "pen", "clear", "beginFill", "endFill", "charCodeAt", "X"};
    const size_t count = sizeof(names) / sizeof(*names);
    u30(abc, count + 1);
    for (size_t i = 0; i < count; ++i)
    {
        string(abc, names[i]);
    }
    const unsigned char spaces[] = {3, 0x16, 0, 0x16, 4, 2, 1, 1};
    append(abc, spaces);
    u30(abc, count + 2);
    for (size_t i = 1; i <= count; ++i)
    {
        abc.push_back(7);
        abc.push_back(i == 2 ? 2 : 1);
        u30(abc, i);
    }
    const bool chain = test == InvokeLoopChain;
    const bool resumed = test >= InvokeResumePaths;
    const bool drawing = invoke_drawing(test);
    const unsigned char runtime_name[] = {0x1b, 1};
    const unsigned char methods[] = {0, 0, 0, 0, 3, 0, 0, 0, 0, 0, 0};
    const unsigned char nested[] = {1, 0, 0, 0, 0};
    const unsigned char script[] = {0, 0, 1, 0, 0};
    append(abc, runtime_name);
    u30(abc, chain ? 3 : 2);
    append(abc, methods);
    if (chain)
    {
        append(abc, nested);
    }
    append(abc, script);
    u30(abc, chain ? 3 : 2);
    const unsigned char setup[] = {
        0xd0, 0x30, 0x60, 2, 0x42, 0, 0xd5, 0xd1, 0x66, 3, 0xd6,
        0x24, 0, 0xd7, 0x24, 12, 0x63, 4, 0x24, 8, 0x63, 5, 0x24, 4, 0x63, 6,
        0x2c, 9, 0xd2, 0x55, 1, 0x63, 7, 0x2c, 14, 0x63, 8, 0x2c, 13, 0x63, 9,
        0x5d, 1, 0x2c, 5, 0x4f, 1, 1};
    Bytes code(setup, setup + sizeof(setup));
    if (test == InvokeLateMiss)
    {
        const unsigned char change[] = {0x2c, 8, 0x63, 8};
        append(code, change);
    }
    if (test >= InvokeLoopDraw && test <= InvokeLoopNaN)
    {
        invoke_loop_inputs(code, test);
    }
    if (test == InvokeForwardMiss)
    {
        const unsigned char string[] = {0x2c, 8, 0x63, 9};
        append(code, string);
    }
    if (resumed)
    {
        const unsigned char totals[] = {0x24, 1, 0x24, 2, 0xa3, 0x63, 10, 0x24, 0, 0x63, 11};
        append(code, totals);
    }
    size_t fault = 0;
    const size_t head = code.size();
    if (drawing)
    {
        const unsigned char fill[] = {0xd2, 0x4f, 10, 0, 0xd2, 0x24, 42, 0x4f, 11, 1};
        append(code, fill);
        if (test == InvokeStoredDraw)
        {
            invoke_stored_prefix(code, test);
        }
        if (test == InvokeReceiver)
        {
            const unsigned char receiver[] = {0xd0, 0xd2, 0x26, 0x20, 0x44, 1, 3};
            append(code, receiver);
        }
        else if (test == InvokeField || test == InvokeKey)
        {
            const unsigned char receiver[] = {0x62, 7};
            append(code, receiver);
            if (test == InvokeKey)
            {
                const unsigned char name[] = {0x2c, 9};
                append(code, name);
            }
            code.push_back(0x66);
            code.push_back(test == InvokeKey ? 15 : 9);
        }
        else
        {
            code.push_back(0xd2);
        }
        const unsigned char origin[] = {0x24, 0, 0x24, 0};
        append(code, origin);
        if (test == InvokeDependentDraw)
        {
            invoke_dependent_value(code, false);
        }
        else if (test == InvokeStoredDraw)
        {
            invoke_stored_result(code, test);
            invoke_stored_consumer(code, test);
        }
        else if (test <= InvokeLateMiss || test >= InvokeLoopDraw)
        {
            unsigned char width[] = {0xd0, 0x62, 4, 0x62, 5, 0x62, 6, 0x44, 1, 3};
            if (test == InvokeString)
            {
                width[1] = 0x2c;
                width[2] = 8;
            }
            append(code, width);
            if (test != InvokeString)
            {
                const unsigned char twice[] = {0x24, 2, 0xa2};
                append(code, twice);
            }
        }
        else
        {
            const unsigned char width[] = {0x62, 4, 0x24, 2, 0xa2};
            append(code, width);
        }
        if (test == InvokeDependentDraw)
        {
            const unsigned char height[] = {0xd0, 0x62, 5, 0x62, 5, 0x62, 6, 0x44, 1, 3};
            append(code, height);
        }
        else if (test == InvokeLateMiss)
        {
            const unsigned char height[] = {0x62, 8};
            append(code, height);
        }
        else
        {
            const unsigned char height[] = {0x62, 5, 0x62, 6, 0xa0};
            append(code, height);
        }
        const unsigned char draw[] = {0x46, 6, 4, 0x29, 0xd2, 0x4f, 12, 0};
        append(code, draw);
    }
    else if (test == InvokeNamed || test == InvokeLate)
    {
        const unsigned char source[] = {0x62, 8};
        append(code, source);
        if (test == InvokeLate)
        {
            const unsigned char key[] = {0x62, 9};
            append(code, key);
        }
        const unsigned char call[] = {0x24, 0, 0x46, static_cast<unsigned char>(test == InvokeLate ? 15 : 13),
                                      1, 0x63, 7};
        append(code, call);
    }
    else if (resumed)
    {
        invoke_resumed_paths(code, test);
    }
    else if (test >= InvokeForwardZero)
    {
        invoke_forward_path(code, test);
    }
    else if (test >= InvokeStoredLocal)
    {
        invoke_stored_prefix(code, test);
        invoke_stored_result(code, test);
        invoke_stored_consumer(code, test);
        const unsigned char store[] = {0x63, 7};
        append(code, store);
    }
    else if (test >= InvokeDependentLocal)
    {
        invoke_dependent_value(code, test == InvokeDependentGuard);
        const unsigned char store[] = {0x63, 7};
        append(code, store);
    }
    else
    {
        unsigned char call[] = {0x62, 7, 0x62, 4, 0x62, 5, 0x62, 6, 0x44, 1, 3};
        if (test == InvokeFalse)
        {
            call[2] = 0x24;
            call[3] = 0;
        }
        append(code, call);
        fault = code.size() - 3;
        if (test == InvokeStatic || test == InvokeThrow || test == InvokeLoopLocal || test == InvokeLoopBudget)
        {
            const unsigned char store[] = {0x63, 7};
            append(code, store);
        }
        else
        {
            const size_t yes = branch(code, 0x11);
            const unsigned char left[] = {0x24, 5, 0x63, 7};
            append(code, left);
            const size_t end = branch(code, 0x10);
            link(code, yes, code.size());
            const unsigned char right[] = {0x24, 9, 0x63, 7};
            append(code, right);
            link(code, end, code.size());
        }
    }
    if (resumed)
    {
        const unsigned char next[] = {0xc2, 11, 0x62, 11};
        append(code, next);
    }
    else
    {
        const unsigned char next[] = {0xc2, 3, 0xd3};
        append(code, next);
    }
    repeat(code, head, rounds);
    if (test >= InvokeForwardZero)
    {
        const unsigned char state[] = {0x5d, 1, 0x62, 9, 0x4f, 1, 1};
        append(code, state);
    }
    const unsigned char result[] = {0x5d, 1, 0x62, 7, 0x4f, 1, 1, 0x47};
    const unsigned char size[] = {0x5d, 1, 0xd1, 0x66, 7, 0x4f, 1, 1, 0x47};
    if (drawing)
    {
        append(code, size);
    }
    else
    {
        append(code, result);
    }
    const size_t handler = code.size();
    if (test == InvokeThrow)
    {
        /* EN: Trace the exception from the catch stack. Only the producer is covered.
         * RU: Вывести исключение со стека обработчика. Защитить только вызов. */
        const unsigned char recover[] = {0x63, 7, 0xd0, 0x30, 0x5d, 1, 0x62, 7, 0x4f, 1, 1, 0x47};
        append(code, recover);
    }
    body(abc, 0, 9, resumed ? 12 : 10, 0, 1, &code[0], code.size());
    if (test == InvokeThrow)
    {
        abc.resize(abc.size() - 2);
        u30(abc, 1);
        u30(abc, fault);
        u30(abc, fault + 3);
        u30(abc, handler);
        u30(abc, 0);
        u30(abc, 0);
        u30(abc, 0);
    }
    const unsigned char begin[] = {0xd0, 0x30};
    Bytes helper(begin, begin + sizeof(begin));
    if (observe_call)
    {
        const unsigned char trace[] = {0x5d, 1, 0x24, 77, 0x4f, 1, 1};
        append(helper, trace);
    }
    if (test >= InvokeLoopDraw && test <= InvokeLoopNaN)
    {
        invoke_loop_body(helper, chain, mapped);
        body(abc, 1, 2, 5, 0, 1, &helper[0], helper.size());
        if (chain)
        {
            body(abc, 2, 2, 2, 0, 1, nested_invoke_body, sizeof(nested_invoke_body));
        }
    }
    else
    {
        helper.push_back(0xd1);
        if ((!observe_call && (test == InvokeWidth || test == InvokeStatic || test == InvokeBranch ||
                              test == InvokeFalse)) || test >= InvokeDependentDraw)
        {
            /* EN: (a * b / c) / 2. All three inputs come from the caller.
             * RU: (a * b / c) / 2. Все три числа взяты из вызывающего кадра. */
            const unsigned char math[] = {0xd2, 0xa2, 0xd3, 0xa3, 0x24, 2, 0xa3};
            append(helper, math);
        }
        helper.push_back(test == InvokeThrow ? 0x03 : 0x48);
        body(abc, 1, 2, 4, 0, 1, &helper[0], helper.size());
    }
    Bytes swf = movie(abc, 0);
    swf[3] = 13;
    return swf;
}


/* EN: Compare each cutoff and the number of observable helper calls. Require
 * one extra native drawing entry for every accepted continuation on x64.
 * RU: Сравнить каждую отсечку и число вызовов помощника. На x64 требовать
 * дополнительный машинный вход для каждого принятого продолжения рисования. */
bool verify_invoke(bool require, bool observe_call)
{
    const char *answers[] = {"24", "24", "24", "24", "24", "24", "12", "9", "88", "88", "5", "12"};
    for (int i = 0; i < InvokeLoopDraw; ++i)
    {
        const InvokeCase test = static_cast<InvokeCase>(i);
        const Bytes swf = invoke_movie(test, 1, observe_call);
        const Outcome base = play(swf, Modes[0], 0);
        const bool helper = observe_call && (test <= InvokeReceiver || test == InvokeStatic ||
            test == InvokeBranch || test == InvokeFalse || test == InvokeThrow);
        if (base.status != FVM_OK || base.lines.size() != (helper ? 3U : 2U) ||
            base.lines.back() != answers[i] || (helper && base.lines[1] != "77"))
        {
            std::fprintf(stderr, "Invoke oracle %d status %d error %.0f work %lu lines %lu last %s\n", i,
                base.status, base.error, base.work, static_cast<unsigned long>(base.lines.size()),
                base.lines.empty() ? "" : base.lines.back().c_str());
            return false;
        }
        for (unsigned long limit = 0; limit <= base.work; ++limit)
        {
            const Outcome ref = limit ? play(swf, Modes[0], limit) : base;
            for (size_t mode = 1; mode < 3; ++mode)
            {
                const Outcome out = play(swf, Modes[mode], limit);
                const bool admitted = test < InvokeStatic && test != InvokeString && test != InvokeLateMiss;
                const bool scalar = !observe_call && (test == InvokeStatic || test == InvokeBranch || test == InvokeFalse);
                const bool inline_draw = !observe_call && test == InvokeWidth;
                if (!general_same_outcome(ref, out) || (!limit && mode == 2 && require &&
                    ((admitted && out.regions < 4) || (scalar && !out.regions) ||
                     ((scalar || inline_draw) && out.native - out.regions != 1))))
                {
                    std::fprintf(stderr, "Invoke %d mode %lu limit %lu status %d/%d work %lu/%lu regions %lu\n",
                        i, static_cast<unsigned long>(mode), limit, ref.status, out.status, ref.work, out.work, out.regions);
                    return false;
                }
            }
        }
    }
    return true;
}


/* EN: Rotate three modes on the same movies. Reject any trace, timing or
 * work mismatch before reporting medians in milliseconds and speedups.
 * RU: Чередовать три режима на одинаковых роликах. Проверить вывод, метки
 * времени и работу до вывода медиан в миллисекундах и ускорения. */
bool benchmark_invoke()
{
    const InvokeCase cases[] = {InvokeWidth, InvokeReceiver, InvokeField, InvokeKey,
                                InvokeStatic, InvokeBranch, InvokeNamed, InvokeLate,
                                InvokeLoopDraw, InvokeLoopLocal, InvokeLoopChain, InvokeLoopNaN,
                                InvokeDependentDraw, InvokeDependentLocal, InvokeDependentGuard,
                                InvokeStoredLocal, InvokeStoredDraw, InvokeStoredBranch, InvokeStoredNaN, InvokeStoredGuard};
    const char *names[] = {"width", "receiver", "field", "key", "static", "branch", "named", "late",
                           "loop draw", "loop local", "loop chain", "loop NaN",
                           "dependent draw", "dependent local", "dependent guard",
                           "stored locals", "stored drawing", "stored branch", "stored NaN", "stored guard"};
    for (size_t i = 0; i < sizeof(cases) / sizeof(*cases); ++i)
    {
        const unsigned long rounds = invoke_drawing(cases[i]) || cases[i] >= InvokeLoopDraw ? 128 : 1001;
        const Bytes swf = invoke_movie(cases[i], rounds, false);
        const Outcome ref = play(swf, Modes[0], 0);
        std::vector<double> samples[3];
        for (size_t run = 0; run < 505; ++run)
        {
            for (size_t shift = 0; shift < 3; ++shift)
            {
                const size_t mode = (run + shift) % 3;
                const Outcome out = play(swf, Modes[mode], 0);
                if (out.status != FVM_OK || out.lines.size() != 2 || out.lines.front() != "start" ||
                    out.end <= out.start || !general_same_outcome(ref, out))
                {
                    std::fprintf(stderr, "Invalid invoke sample %s mode %d run %lu\n",
                        names[i], Modes[mode], static_cast<unsigned long>(run));
                    return false;
                }
                if (run >= 4)
                {
                    samples[mode].push_back(out.end - out.start);
                }
            }
        }
        double median[3];
        for (size_t mode = 0; mode < 3; ++mode)
        {
            std::sort(samples[mode].begin(), samples[mode].end());
            median[mode] = samples[mode][samples[mode].size() / 2];
        }
        std::printf("%s n=501 rounds=%lu interpreter=%.5f legacy=%.5f register=%.5f I/R=%.3f S/R=%.3f\n",
            names[i], rounds, median[0], median[1], median[2], median[0] / median[2], median[1] / median[2]);
    }
    return true;
}
