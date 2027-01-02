/* Copyright (c) 2027 bhgv
 * [GC:] EN: Verify exits inside the callee and the caller's continuation after its return.
 * RU: Проверить выход внутри метода и продолжение вызывающего после его возврата.
 */


/* EN: Add to the rooted receiver 700 times, then execute a distinct caller
 * store before its next trip. Neither the return nor that store can be replayed.
 * RU: Прибавить к удерживаемому получателю 700 раз, затем выполнить отдельную
 * запись в вызывающем. Возврат и эту запись нельзя исполнить повторно. */
Bytes nested_suspend_movie(bool alternating)
{
    const unsigned char init[] = {0xd0, 0x30, 0x25};
    Bytes bump(init, init + sizeof(init));
    u30(bump, 700);
    bump.push_back(0xd6);
    const size_t head = bump.size();
    const unsigned char step[] = {0xd0, 0x2a, 0x66, 5, 0xd1, 0xa0, 0x61, 5, 0xc3, 2, 0xd2};
    append(bump, step);
    link(bump, branch(bump, 0x11), head);
    bump.push_back(0x47);

    if (alternating)
    {
        const Bytes run = sliced_counted_caller(false, false);
        return sliced_field_movie(SlicedLinearCall, false, 1, 3, &run, false, &bump);
    }

    const unsigned char setup[] = {0xd0, 0x30, 0xd2, 0x63, 4};
    Bytes run(setup, setup + sizeof(setup));
    const size_t outer = run.size();
    const unsigned char invoke[] = {0xd0, 0x24, 1, 0x4f, 6, 1};
    append(run, invoke);
    const size_t after = branch(run, 0x10);
    link(run, after, run.size());
    const unsigned char publish[] = {0xd0, 0x2a, 0x66, 5, 0x24, 2, 0xa0, 0x61, 5, 0xc3, 4, 0x62, 4};
    append(run, publish);
    link(run, branch(run, 0x11), outer);
    const unsigned char result[] = {0xd0, 0x66, 5, 0x48};
    append(run, result);
    return sliced_field_movie(SlicedLinearCall, false, 1, 2, &run, false, &bump);
}


/* [GC:] EN: Identify a native exit before the ordinary callee plan was selected.
 * RU: Отличить машинный выход до выбора штатного плана вызываемого метода. */
struct NestedSuspendProbe
{
    SlicedFieldProbe field;
    bool entered_inline;
};


/* EN: Inspect the callee on the first new machine boundary.
 * RU: Проверить состояние вызываемого метода на первой машинной границе. */
FVM_Result nested_suspend_checkpoint(void *data, bool &pause)
{
    NestedSuspendProbe &probe = *static_cast<NestedSuspendProbe *>(data);
    FVM_Context &context = *probe.field.work.context;
    const bool first = !probe.field.work.samples;
    const FVM_Result status = sliced_field_checkpoint(&probe.field, pause);
    if (first && probe.field.work.samples)
    {
        const FVM_AVM2Movie *const movie = fvm_avm2_domain_plan(context.avm2_calling_movie);
        probe.entered_inline = movie && !movie->methods[3].register_jit_attempted;
    }
    return status;
}


/* EN: Install the combined field and machine entry probe.
 * RU: Подключить наблюдателя полей и машинного входа. */
FVM_Result install_nested_suspend_probe(FVM_Context *context, void *data)
{
    NestedSuspendProbe &probe = *static_cast<NestedSuspendProbe *>(data);
    probe.field.work.context = context;
    fvm_debug_set_checkpoint_probe(context, nested_suspend_checkpoint, data);
    return FVM_OK;
}


/* [GC:] EN: Collect and cancel while a partial callee result is visible. Compare
 * exact work at cutoffs around the first suspension and both method returns.
 * RU: Собрать мусор и отменить вызов, когда виден неполный результат. Сверить
 * точный учёт у первой остановки и по обе стороны возвратов. */
bool verify_nested_suspend(bool require, bool alternating)
{
    const Bytes swf = nested_suspend_movie(alternating);
    const Outcome base = play(swf, Modes[0], 0);
    const char *const answers[] = {alternating ? "2830" : "1414", alternating ? "1410" : "1414",
        alternating ? "1420" : "20"};
    if (base.status != FVM_OK || base.lines != std::vector<std::string>(answers, answers + 3))
    {
        std::fprintf(stderr, "nested suspend invalid fixture status %d work %lu\n", base.status, base.work);
        return false;
    }
    for (size_t mode = 1; mode < sizeof(Modes) / sizeof(*Modes); ++mode)
    {
        NestedSuspendProbe nested = NestedSuspendProbe();
        SlicedFieldProbe &probe = nested.field;
        probe.collect = true;
        const Outcome out = play(swf, Modes[mode], 0, install_nested_suspend_probe, &nested);
        if (!general_same_outcome(base, out))
        {
            std::fprintf(stderr, "nested suspend mode %d status %d work %lu vs %lu\n",
                Modes[mode], out.status, out.work, base.work);
            return false;
        }
        if (mode == 2 && require)
        {
            if (!full_sliced_field_doses(probe, 1) || !probe.collected || !nested.entered_inline ||
                probe.first <= 10 || probe.first >= 710)
            {
                std::fprintf(stderr, "nested suspend regions=%lu samples=%lu first=%g work=%lu..%lu gc=%d inline=%d\n",
                    out.regions, static_cast<unsigned long>(probe.work.samples), probe.first, probe.work.before,
                    probe.work.resumed[0], probe.collected, nested.entered_inline);
                return false;
            }
            SlicedFieldProbe canceled = SlicedFieldProbe();
            canceled.work.cancel_at = probe.work.resumed[0];
            const Outcome stopped = play(swf, Modes[mode], 0, install_sliced_field_probe, &canceled);
            if (stopped.status != FVM_ERROR || stopped.work != canceled.work.cancel_at ||
                canceled.last != probe.first || !stopped.lines.empty())
            {
                return false;
            }
            if (!alternating)
            {
                SlicedFieldProbe changed = SlicedFieldProbe();
                changed.mutate = changed.fractional = true;
                const Outcome resumed = play(swf, Modes[mode], 0, install_sliced_field_probe, &changed);
                const char *const adjusted[] = {"1514.5", "1514.5", "20"};
                if (!changed.changed || resumed.status != FVM_OK || resumed.work != base.work ||
                    resumed.lines != std::vector<std::string>(adjusted, adjusted + 3))
                {
                    return false;
                }
            }
        }
    }
    const unsigned long points[] = {48, FVM_AVM2_REGISTER_POLL_WORK, base.work / 2, base.work};
    for (size_t point = 0; point < sizeof(points) / sizeof(*points); ++point)
    {
        for (unsigned long limit = points[point] - 16; limit <= points[point] + 16; ++limit)
        {
            const Outcome expected = play(swf, Modes[0], limit);
            for (size_t mode = 1; mode < sizeof(Modes) / sizeof(*Modes); ++mode)
            {
                const Outcome out = play(swf, Modes[mode], limit);
                if (!general_same_outcome(expected, out))
                {
                    std::fprintf(stderr, "nested suspend cutoff %lu mode %d status %d vs %d work %lu vs %lu\n",
                        limit, Modes[mode], out.status, expected.status, out.work, expected.work);
                    return false;
                }
            }
        }
    }
    return true;
}


/* EN: Exercise both a fixed receiver and changing receivers in the resident loop.
 * RU: Проверить постоянного и сменяющихся получателей в машинном цикле. */
bool verify_nested_suspend(bool require)
{
    return verify_nested_suspend(require, false) && verify_nested_suspend(require, true);
}
