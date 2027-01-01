/* Copyright (c) 2027 bhgv
 * EN: Exercise typed pane calls, binding changes and late failure without a desktop window.
 * RU: Проверить типизированные вызовы панелей, смену метода и поздний отказ без окна.
 */


/* EN: One host terminal used for exactly one playback.
 * RU: Один тестовый терминал на один запуск. */
struct DrawProbe
{
    FVM_PaneBinding request; /* Unary Boolean operation. */
    FVM_PaneBinding stamp;   /* Numeric revision operation. */
    FVM_Object *port;        /* Borrowed from the global slot. */
    FVM_Object *item;        /* Borrowed only for an identity check. */
    unsigned int requests;   /* Completed request callbacks. */
    unsigned int revisions;  /* Observed sequential revisions. */
    unsigned int ordinary;   /* Calls after replacement by an ordinary method. */
    bool replace;            /* Replace the binding at the first request. */
    bool reject;             /* Return false from the typed implementation itself. */
    bool debug;              /* Attach a source debugger to inspect staged arguments. */
    unsigned int stops;      /* Source stops delivered before the call. */
    bool charge;             /* Consume nested work before the caller stores its result. */
    bool fail;               /* Stop with an error after the first stamp. */
};


/* EN: Simulate an ordinary replacement with a different result.
 * RU: Имитировать замену обычной функцией с другим ответом. */
FVM_Result replaced_draw(FVM_Context *, FVM_Object *, unsigned int count, const FVM_Value *args,
                         FVM_Value *out, void *data)
{
    DrawProbe &probe = *static_cast<DrawProbe *>(data);
    if (count != 1 || args[0].object != probe.item)
    {
        return FVM_ERROR;
    }
    ++probe.ordinary;
    fvm_value_boolean(out, 0);
    return FVM_OK;
}


/* [GC:] EN: Check request identity and callback barrier. Replacing the method
 * here must affect the very next visit to this compiled site.
 * RU: Проверить идентичность запроса и барьер. Замена метода должна быть
 * видна уже при следующем входе в этот машинный участок. */
FVM_PaneReply draw_request(FVM_Context *context, void *data, FVM_Object *item,
                           double revision, FVM_Object *metadata)
{
    DrawProbe &probe = *static_cast<DrawProbe *>(data);
    FVM_PaneReply reply = {FVM_ERROR, 0};
    if (!context->gc_native_depth || metadata || revision != 0 || !item || (probe.item && item != probe.item))
    {
        return reply;
    }
    probe.item = item;
    ++probe.requests;
    reply.status = probe.replace ? fvm_object_define_method_rooted(context, probe.port,
        "repaintCameraPane", replaced_draw, data, 0) : FVM_OK;
    if (probe.charge)
    {
        FVM_ExecutionWorkScope nested(context);
        reply.status = nested.step(2);
    }
    reply.accepted = !probe.reject;
    return reply;
}


/* EN: Observe a raw revision and a void return. Failure must not retry the operation.
 * RU: Получить числовую ревизию и вернуть void. Отказ не должен повторять операцию. */
FVM_PaneReply draw_stamp(FVM_Context *context, void *data, FVM_Object *item,
                           double revision, FVM_Object *metadata)
{
    DrawProbe &probe = *static_cast<DrawProbe *>(data);
    FVM_PaneReply reply = {FVM_ERROR, FVM_PANE_VOID};
    if (!context->gc_native_depth || metadata || item != probe.item || revision != probe.revisions)
    {
        return reply;
    }
    ++probe.revisions;
    reply.status = probe.fail ? FVM_INVALID_ARGUMENT : FVM_OK;
    return reply;
}


/* EN: Inspect the exact receiver and request after the compiler's last copy.
 * RU: Сверить получателя и запрос сразу после последней пересылки компилятора. */
FVM_Result draw_stop(FVM_Context *context, const FVM_DebugBreakpoint *point, void *data)
{
    DrawProbe &probe = *static_cast<DrawProbe *>(data);
    FVM_Value port, item;
    if (point->line != 41 || fvm_crash_register(context, 0, 5, &port) != FVM_OK ||
        port.type != FVM_VALUE_OBJECT || port.object != probe.port ||
        fvm_crash_register(context, 0, 7, &item) != FVM_OK || item.type != FVM_VALUE_OBJECT ||
        (probe.item && item.object != probe.item))
    {
        return FVM_ERROR;
    }
    ++probe.stops;
    return FVM_OK;
}


/* [GC:] EN: Install the two methods on a rooted terminal before running the SWF.
 * RU: Установить два метода на удерживаемом терминале перед исполнением SWF. */
FVM_Result setup_draw(FVM_Context *context, void *data)
{
    DrawProbe &probe = *static_cast<DrawProbe *>(data);
    if (probe.debug && (fvm_debug_set_breakpoint_handler(context, draw_stop, data) != FVM_OK ||
        fvm_debug_set_abc_source_breakpoint(context, "Pane.as", 41, 1) != FVM_OK))
    {
        return FVM_ERROR;
    }
    FVM_Value port;
    fvm_value_undefined(&port);
    if (fvm_object_create(context, &probe.port) != FVM_OK)
    {
        return FVM_ERROR;
    }
    port.type = FVM_VALUE_OBJECT;
    port.object = probe.port;
    const FVM_PaneBinding request = {draw_request, data, FVM_PANE_OBJECT_ARGS};
    const FVM_PaneBinding stamp = {draw_stamp, data, FVM_PANE_REVISION_ARGS};
    probe.request = request;
    probe.stamp = stamp;
    if (fvm_set_global(context, "styxTerminal", &port) != FVM_OK ||
        fvm_object_define_method_rooted(context, probe.port, "repaintCameraPane", fvm_avm2_pane_adapter,
            &probe.request, 0) != FVM_OK)
    {
        return FVM_ERROR;
    }
    return fvm_object_define_method_rooted(context, probe.port, "stampSourceGutter", fvm_avm2_pane_adapter,
        &probe.stamp, 0);
}


/* EN: Repeat a Boolean request and a revision stamp. Check the last result
 * through a local or use it directly in a forward conditional.
 * RU: Повторить запрос и запись ревизии. Проверить ответ через локальную
 * переменную либо использовать его сразу в прямом условном переходе. */
Bytes draw_movie(unsigned long rounds, bool direct, bool debug = false, size_t extra = 0, bool discard = false)
{
    const unsigned char pools[] = {16, 0, 46, 0, 0, 0, 0, 7};
    Bytes abc(pools, pools + sizeof(pools));
    string(abc, "trace");
    string(abc, "flashvm");
    string(abc, "StyxTerminal");
    string(abc, "repaintCameraPane");
    string(abc, "stampSourceGutter");
    string(abc, "start");
    if (debug)
    {
        ++abc[sizeof(pools) - 1];
        string(abc, "Pane.as");
    }
    const unsigned char tables[] = {3, 0x16, 0, 0x16, 2, 0, 5, 7, 1, 1, 7, 2, 3, 7, 1, 4, 7, 1, 5,
        1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 1};
    append(abc, tables);
    const unsigned char setup[] = {0xd0, 0x30, 0x60, 2, 0xd5, 0x55, 0, 0xd6, 0x24, 0, 0xd7};
    Bytes code(setup, setup + sizeof(setup));
    if (rounds > 2)
    {
        const unsigned char warm[] = {0xd1, 0xd2, 0x4f, 3, 1};
        append(code, warm);
    }
    const unsigned char start[] = {0x5d, 1, 0x2c, 6, 0x4f, 1, 1};
    append(code, start);
    const size_t head = code.size();
    /* EN: Staging like the AS3 compiler, including a read of the previous write.
     * RU: Подготовка как у компилятора AS3 с чтением только что записанной локальной. */
    const unsigned char staging[] = {0x21, 0x63, 5, 0xd1, 0x63, 5, 0xd2, 0x63, 6, 0x62, 6, 0x63, 7};
    append(code, staging);
    for (size_t pair = 0; pair < extra; ++pair)
    {
        const unsigned char copy[] = {0x62, 7, 0x63, 7};
        append(code, copy);
    }
    if (debug)
    {
        const unsigned char mark[] = {0xf1, 7, 0xf0, 41};
        append(code, mark);
    }
    const unsigned char call[] = {0x62, 5, 0x62, 7, 0x46, 3, 1};
    append(code, call);
    if (discard)
    {
        code.push_back(0x29);
        code.push_back(0x26);
    }
    else if (direct)
    {
        const size_t yes = branch(code, 0x11);
        code.push_back(0x27);
        const size_t join = branch(code, 0x10);
        link(code, yes, code.size());
        code.push_back(0x26);
        link(code, join, code.size());
    }
    const unsigned char stamp[] = {0x63, 4, 0xd1, 0xd2, 0xd3, 0x4f, 4, 2, 0xc2, 3, 0xd3};
    append(code, stamp);
    repeat(code, head, rounds);
    const unsigned char done[] = {0x5d, 1, 0x62, 4, 0x4f, 1, 1, 0x47};
    append(code, done);
    body(abc, 0, 3, 8, 0, 1, &code[0], code.size());
    return movie(abc, 0);
}


/* EN: Compare effects, results and guest work at each instruction ceiling.
 * RU: Сверить эффекты, ответы и объём работы при каждом лимите команд. */
bool verify_draw(bool require)
{
    for (unsigned int scenario = 0; scenario < 10; ++scenario)
    {
        const bool direct = scenario == 1 || scenario == 2 || scenario == 4;
        const size_t extra = scenario == 6 ? 4 : scenario == 7 ? 5 : 0;
        const Bytes swf = draw_movie(2, direct, scenario == 5, extra, scenario == 8);
        DrawProbe options = DrawProbe();
        options.replace = scenario == 2;
        options.fail = scenario == 3;
        options.reject = scenario == 4;
        options.debug = scenario == 5;
        options.charge = scenario == 9;
        unsigned long work = 0;
        for (unsigned long limit = 0; limit <= work; ++limit)
        {
            DrawProbe baseline = options;
            const Outcome ref = play(swf, Modes[0], limit, setup_draw, &baseline);
            if (!limit)
            {
                work = ref.work;
                const char *answer = options.replace || options.reject ? "false" : "true";
                if (baseline.stops != (options.debug ? 2U : 0U) || ref.status != (options.fail ? FVM_INVALID_ARGUMENT : FVM_OK) ||
                    baseline.revisions != (options.fail ? 1U : 2U) || baseline.ordinary != options.replace ||
                    (!options.fail && (ref.lines.size() != 2 || ref.lines.back() != answer)))
                {
                    std::fprintf(stderr, "pane oracle %u status %d work %lu calls %u stamps %u\n",
                        scenario, ref.status, ref.work, baseline.requests, baseline.revisions);
                    return false;
                }
            }
            for (size_t i = 1; i < sizeof(Modes) / sizeof(*Modes); ++i)
            {
                DrawProbe probe = options;
                const Outcome out = play(swf, Modes[i], limit, setup_draw, &probe);
                /* EN: With nine pairs the second stamp straddles the 64-step poll.
                 * RU: При девяти парах вторая запись пересекает опрос на шаге 64. */
                const unsigned long entries = options.debug ? 0 : options.fail ? 2 :
                    options.replace || scenario == 7 ? 3 : 4;
                if (!general_same_outcome(ref, out) || baseline.requests != probe.requests ||
                    baseline.revisions != probe.revisions || baseline.ordinary != probe.ordinary || baseline.stops != probe.stops ||
                    (require && !limit && out.regions != (i == 2 ? entries : 0)))
                {
                    std::fprintf(stderr, "pane case %u limit %lu mode %d work %lu/%lu regions %lu calls %u stamps %u\n",
                        scenario, limit, Modes[i], ref.work, out.work, out.regions, probe.requests, probe.revisions);
                    return false;
                }
            }
        }
    }
    return true;
}


/* EN: Time one request and one stamp per iteration with a minimal terminal.
 * The direct variant branches on the reply. No scene capture or raster work.
 * RU: Измерить запрос и запись ревизии на итерацию с простым терминалом.
 * Вариант direct ветвится по ответу. Захват сцены и растеризация исключены. */
bool measure_draw(bool direct)
{
    const unsigned long rounds = 2048;
    const Bytes swf = draw_movie(rounds, direct);
    const char *names[] = {"interpreter", "legacy", "register"};
    unsigned long work = 0;
    for (size_t i = 0; i < sizeof(Modes) / sizeof(*Modes); ++i)
    {
        std::vector<double> times;
        unsigned long regions = 0;
        for (size_t sample = 0; sample < 7; ++sample)
        {
            DrawProbe probe = DrawProbe();
            const Outcome out = play(swf, Modes[i], 0, setup_draw, &probe);
            if (out.status != FVM_OK || out.lines.size() != 2 || out.lines[0] != "start" || out.lines[1] != "true" ||
                probe.requests != rounds + 1 || probe.revisions != rounds || probe.ordinary ||
                (work && out.work != work) || (sample && out.regions != regions) || !(out.end > out.start))
            {
                return false;
            }
            work = out.work;
            regions = out.regions;
            times.push_back(out.end - out.start);
        }
        std::sort(times.begin(), times.end());
        std::printf("pane-%s %s %.4f ms, %lu request/stamp pairs, work=%lu regions=%lu\n",
            direct ? "branch" : "local", names[i], times[times.size() / 2], rounds, work, regions);
    }
    return true;
}
