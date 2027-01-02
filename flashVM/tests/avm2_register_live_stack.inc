/* Copyright (c) 2027 bhgv
 * [GC:] EN: Verify native resumption of callee loops with retained operands.
 * RU: Проверить машинное продолжение вызванных циклов с живыми операндами.
 */

/* [GC:] EN: Carry the receiver and an updating Number in the callee's operand
 * stack. Pass the result through two nested getters and the original caller.
 * RU: Сохранять получателя и изменяемый Number в стеке цикла. Передать
 * результат через два вложенных геттера в исходный вызывающий метод. */
Bytes nested_live_stack_movie(bool branching = false, bool selected = false, bool multiple = false)
{
    const unsigned char init[] = {0xd0, 0x30, 0xd0, 0x24, 2, 0xd1, 0xd6};
    Bytes bump(init, init + sizeof(init));
    const size_t head = bump.size();
    const unsigned char step[] = {0xd0, 0x2a, 0x66, 5, 0xd1, 0xa0, 0x61, 5, 0x24, 1, 0xa0, 0xc3, 2, 0xd2};
    append(bump, step);
    link(bump, branch(bump, 0x11), head);
    const unsigned char result[] = {0x2b, 0x66, 5, 0xa0, 0x48};
    append(bump, result);

    const unsigned char scope[] = {0xd0, 0x30};
    Bytes middle(scope, scope + sizeof(scope));
    if (branching)
    {
        const unsigned char flag[] = {0x24, 0};
        append(middle, flag);
        const size_t other = branch(middle, 0x11);
        const size_t skip = branch(middle, 0x10);
        link(middle, other, middle.size());
        middle.push_back(0x02);
        link(middle, skip, middle.size());
    }
    const unsigned char middle_init[] = {0xd0, 0x24, 20, 0x61, 5};
    append(middle, middle_init);
    if (multiple)
    {
        /* Complete a short call before entering the long call in the same frame. */
        const unsigned char short_call[] = {0xd0, 0x24, 8, 0x4f, 6, 1};
        append(middle, short_call);
    }
    const unsigned char prefix[] = {0x24, 6, 0xd0, 0x25};
    append(middle, prefix);
    u30(middle, 700);
    const unsigned char invoke[] = {0x46, 6, 1, 0xa0};
    append(middle, invoke);
    if (branching)
    {
        const size_t skip = branch(middle, 0x10);
        middle.push_back(0x02);
        link(middle, skip, middle.size());
    }
    middle.push_back(0x48);
    const unsigned char outer_get[] = {0xd0, 0x30, 0x24, 5, 0xd0, 0x66, 10, 0xa0, 0x48};
    const Bytes getter(outer_get, outer_get + sizeof(outer_get));

    const unsigned char setup[] = {0xd0, 0x30, 0x24, 2, 0x63, 4};
    Bytes run(setup, setup + sizeof(setup));
    const size_t outer = run.size();
    if (selected)
    {
        const unsigned char parity[] = {0x62, 4, 0x24, 1, 0xa8};
        const unsigned char take_self[] = {0xd0, 0x63, 5};
        const unsigned char take_peer[] = {0xd1, 0x63, 5};
        append(run, parity);
        const size_t odd = branch(run, 0x11);
        append(run, take_self);
        const size_t join = branch(run, 0x10);
        link(run, odd, run.size());
        append(run, take_peer);
        link(run, join, run.size());
        run.push_back(0x62);
        run.push_back(5);
    }
    else
    {
        run.push_back(0xd0);
    }
    const unsigned char expression[] = {0x2a, 0x2a, 0x66, 5, 0x2b, 0x66, 9, 0xa0, 0x61, 5, 0xc3, 4, 0x62, 4};
    append(run, expression);
    link(run, branch(run, 0x11), outer);
    const unsigned char output[] = {0xd0, 0x66, 5, 0x48};
    append(run, output);
    return sliced_field_movie(SlicedLinearCall, false, 1, 2, &run, false, &bump, 6, &getter, 3, &middle, 5);
}


/* [GC:] EN: Require an exit before the ordinary callee plan was built, then
 * restore three active inline frames and a loop-carried rooted operand.
 * RU: Потребовать выход до компиляции штатного плана, затем восстановить
 * три встроенных кадра и удерживаемый операнд, переносимый между витками. */
bool verify_nested_live_stack(bool require, bool branching = false, bool selected = false, bool multiple = false)
{
    const Bytes swf = nested_live_stack_movie(branching, selected, multiple);
    const Outcome base = play(swf, Modes[0], 0);
    const char *const own = selected ? (multiple ? "490807" : "490743") : (multiple ? "981604" : "981476");
    const char *const answers[] = {own, own, selected ? (multiple ? "490817" : "490753") : "20"};
    if (base.status != FVM_OK || base.lines != std::vector<std::string>(answers, answers + 3))
    {
        std::fprintf(stderr, "nested live stack fixture status %d work %lu\n", base.status, base.work);
        return false;
    }
    for (size_t mode = 1; mode < sizeof(Modes) / sizeof(*Modes); ++mode)
    {
        NestedSuspendProbe probe = NestedSuspendProbe();
        probe.field.collect = true;
        const Outcome out = play(swf, Modes[mode], 0, install_nested_suspend_probe, &probe);
        if (!general_same_outcome(base, out) || (require && mode == 2 &&
            (!probe.entered_inline || !probe.entered_stack || !probe.field.collected || !probe.collected_stack ||
             !full_sliced_field_doses(probe.field, 1) || probe.field.second <= probe.field.first ||
             probe.field.work.resumed[1] - probe.field.work.resumed[0] > FVM_AVM2_REGISTER_POLL_WORK ||
             probe.field.first <= 20 || probe.field.first >= 490020)))
        {
            std::fprintf(stderr, "nested live stack mode %d status %d work %lu/%lu regions %lu field %.0f..%.0f inline %d stack %d\n",
                Modes[mode], out.status, out.work, base.work, out.regions, probe.field.first, probe.field.second,
                probe.entered_inline, probe.entered_stack);
            return false;
        }
        if (require && mode == 2)
        {
            const double fields[] = {probe.field.first, probe.field.second};
            for (size_t stop = 0; stop < sizeof(fields) / sizeof(*fields); ++stop)
            {
                SlicedFieldProbe canceled = SlicedFieldProbe();
                canceled.work.cancel_at = probe.field.work.resumed[stop];
                const Outcome stopped = play(swf, Modes[mode], 0, install_sliced_field_probe, &canceled);
                if (stopped.status != FVM_ERROR || stopped.work != canceled.work.cancel_at ||
                    canceled.last != fields[stop] || !stopped.lines.empty())
                {
                    return false;
                }
            }
        }
    }
    const unsigned long points[] = {FVM_AVM2_REGISTER_POLL_WORK, base.work / 2, base.work};
    for (size_t point = 0; point < sizeof(points) / sizeof(*points); ++point)
    {
        for (unsigned long limit = points[point] - 12; limit <= points[point] + 12; ++limit)
        {
            if (!general_same_outcome(play(swf, Modes[0], limit), play(swf, Modes[2], limit)))
            {
                std::fprintf(stderr, "nested live stack cutoff %lu\n", limit);
                return false;
            }
        }
    }
    return true;
}
