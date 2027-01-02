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


/* EN: Enter the dynamic loop through a Number argument. A short getter and
 * the alternative literal feed the same rooted field on the two paths.
 * RU: Передать границу цикла в аргументе Number. Короткий геттер и литерал
 * поступают в одно удерживаемое поле по разным ветвям. */
Bytes nested_value_movie(double bound, bool top_tested)
{
    const unsigned char init[] = {0xd0, 0x30, 0x24, 0, 0xd6};
    Bytes bump(init, init + sizeof(init));
    const size_t enter = top_tested ? branch(bump, 0x10) : 0;
    const size_t head = bump.size();
    const unsigned char parity[] = {0xd2, 0x24, 1, 0xa8};
    append(bump, parity);
    const size_t even = branch(bump, 0x12);
    const unsigned char odd_write[] = {0xd0, 0x2a, 0x66, 5, 0x24, 1, 0xa0, 0x61, 5};
    append(bump, odd_write);
    const size_t join = branch(bump, 0x10);
    link(bump, even, bump.size());
    const unsigned char even_write[] = {0xd0, 0x2a, 0x66, 5, 0xd0, 0x66, 9, 0xa0, 0x61, 5};
    append(bump, even_write);
    link(bump, join, bump.size());
    const unsigned char step[] = {0x92, 2};
    append(bump, step);
    if (top_tested)
    {
        link(bump, enter, bump.size());
    }
    const unsigned char test[] = {0xd2, 0xd1};
    append(bump, test);
    link(bump, branch(bump, 0x15), head);
    const unsigned char returned[] = {0xd2, 0x48};
    append(bump, returned);

    const unsigned char setup[] = {0xd0, 0x30, 0x24, 2, 0x63, 4};
    Bytes run(setup, setup + sizeof(setup));
    const size_t outer = run.size();
    const unsigned char expression[] = {
        0xd0, 0x2a, 0x66, 5, 0xd0, 0xd2, 0x46, 6, 1,
        0xa0, 0xd0, 0x66, 9, 0xa0, 0x61, 5, 0xc3, 4, 0x62, 4
    };
    append(run, expression);
    link(run, branch(run, 0x11), outer);
    const unsigned char result[] = {0xd0, 0x66, 5, 0x48};
    append(run, result);
    const unsigned char amount[] = {0x24, 2, 0x48};
    const Bytes getter(amount, amount + sizeof(amount));
    return sliced_field_movie(SlicedLinearCall, false, 1, bound, &run, false, &bump, 5, &getter, 4);
}


/* [GC:] EN: Keep the caller's rooted receiver and saved Number on the resumed
 * operand stack. Compare dynamic calls, input cutoffs and the untouched suffix.
 * RU: Сохранить удерживаемого получателя и Number в восстановленном стеке
 * вызывающего. Сверить переменные вызовы, отсечки и ещё не исполненный хвост. */
bool verify_nested_value(bool require)
{
    const double bounds[] = {700.25, 530.25, 3.0, -2.0, -2.0};
    const bool top_tested[] = {false, true, false, false, true};
    const double completed_field[] = {1062, 807, 0, 0, 0};
    const char *const result[] = {"1416", "1076", "20", "16", "14"};
    for (size_t scenario = 0; scenario < sizeof(bounds) / sizeof(*bounds); ++scenario)
    {
        const Bytes swf = nested_value_movie(bounds[scenario], top_tested[scenario]);
        const bool long_call = completed_field[scenario] != 0;
        const Outcome base = play(swf, Modes[0], 0);
        const char *const answers[] = {result[scenario], result[scenario], "20"};
        if (base.status != FVM_OK || base.lines != std::vector<std::string>(answers, answers + 3))
        {
            std::fprintf(stderr, "nested value fixture %lu status %d work %lu\n",
                static_cast<unsigned long>(scenario), base.status, base.work);
            return false;
        }
        for (size_t mode = 1; mode < sizeof(Modes) / sizeof(*Modes); ++mode)
        {
            NestedSuspendProbe probe = NestedSuspendProbe();
            probe.field.collect = true;
            const Outcome out = play(swf, Modes[mode], 0, install_nested_suspend_probe, &probe);
            if (!general_same_outcome(base, out) || (require && mode == 2 && long_call &&
                (!probe.entered_inline || !probe.field.collected || !full_sliced_field_doses(probe.field, 1) ||
                 probe.field.first <= 10 || probe.field.first >= completed_field[scenario])))
            {
                std::fprintf(stderr, "nested value mode %d status %d work %lu/%lu regions %lu first %.1f inline %d\n",
                    Modes[mode], out.status, out.work, base.work, out.regions, probe.field.first, probe.entered_inline);
                return false;
            }
        }
        if (long_call)
        {
            const unsigned long points[] = {FVM_AVM2_REGISTER_POLL_WORK, base.work / 2, base.work};
            for (size_t point = 0; point < sizeof(points) / sizeof(*points); ++point)
            {
                for (unsigned long limit = points[point] - 12; limit <= points[point] + 12; ++limit)
                {
                    if (!general_same_outcome(play(swf, Modes[0], limit), play(swf, Modes[2], limit)))
                    {
                        std::fprintf(stderr, "nested value cutoff %lu\n", limit);
                        return false;
                    }
                }
            }
        }
    }
    return true;
}


/* EN: Leave an operand in both the root caller and a straight getter while
 * the getter's long callee mutates the field and reaches a checkpoint.
 * RU: Оставить операнд и в исходном кадре, и в прямом геттере, пока
 * длинный метод меняет поле и доходит до контрольной точки. */
Bytes nested_wrapper_movie()
{
    Bytes bump = sliced_counted_callee(true);
    bump.pop_back();
    const unsigned char result[] = {0x24, 3, 0x48};
    append(bump, result);
    const unsigned char init[] = {0xd0, 0x30, 0xd0, 0x24, 20, 0x61, 5, 0x24, 6, 0xd0, 0x25};
    Bytes getter(init, init + sizeof(init));
    u30(getter, 700);
    const unsigned char invoke[] = {0x46, 6, 1, 0xa0, 0x48};
    append(getter, invoke);

    const unsigned char setup[] = {0xd0, 0x30, 0x24, 2, 0x63, 4};
    Bytes run(setup, setup + sizeof(setup));
    const size_t outer = run.size();
    const unsigned char expression[] = {
        0xd0, 0x2a, 0x66, 5, 0xd0, 0x66, 9, 0xa0, 0x61, 5, 0xc3, 4, 0x62, 4
    };
    append(run, expression);
    link(run, branch(run, 0x11), outer);
    const unsigned char output[] = {0xd0, 0x66, 5, 0x48};
    append(run, output);
    return sliced_field_movie(SlicedLinearCall, false, 1, 2, &run, false, &bump, 5, &getter);
}


/* [GC:] EN: Require an exit inside the getter's call. Check both operand
 * stacks, the already executed prefix, cancellation, GC and budget cutoffs.
 * RU: Потребовать выход внутри вызова из геттера. Сверить оба стека,
 * исполненный префикс, отмену, сборку мусора и отсечки бюджета. */
bool verify_nested_wrapper(bool require)
{
    const Bytes swf = nested_wrapper_movie();
    const Outcome base = play(swf, Modes[0], 0);
    const char *const answers[] = {"28", "28", "20"};
    if (base.status != FVM_OK || base.lines != std::vector<std::string>(answers, answers + 3))
    {
        std::fprintf(stderr, "nested wrapper fixture status %d work %lu\n", base.status, base.work);
        return false;
    }
    for (size_t mode = 1; mode < sizeof(Modes) / sizeof(*Modes); ++mode)
    {
        NestedSuspendProbe probe = NestedSuspendProbe();
        probe.field.collect = true;
        const Outcome out = play(swf, Modes[mode], 0, install_nested_suspend_probe, &probe);
        if (!general_same_outcome(base, out) || (require && mode == 2 &&
            (!probe.entered_inline || !probe.field.collected || !full_sliced_field_doses(probe.field, 1) ||
             probe.field.first <= 20 || probe.field.first >= 490020)))
        {
            std::fprintf(stderr, "nested wrapper mode %d status %d work %lu/%lu regions %lu first %.0f inline %d\n",
                Modes[mode], out.status, out.work, base.work, out.regions, probe.field.first, probe.entered_inline);
            return false;
        }
        if (require && mode == 2)
        {
            SlicedFieldProbe canceled = SlicedFieldProbe();
            canceled.work.cancel_at = probe.field.work.resumed[0];
            const Outcome stopped = play(swf, Modes[mode], 0, install_sliced_field_probe, &canceled);
            if (stopped.status != FVM_ERROR || stopped.work != canceled.work.cancel_at ||
                canceled.last != probe.field.first || !stopped.lines.empty())
            {
                return false;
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
                std::fprintf(stderr, "nested wrapper cutoff %lu\n", limit);
                return false;
            }
        }
    }
    return true;
}


/* [GC:] EN: Carry the receiver and an updating Number in the callee's operand
 * stack. Pass the result through two nested getters and the original caller.
 * RU: Сохранять получателя и изменяемый Number в стеке цикла. Передать
 * результат через два вложенных геттера в исходный вызывающий метод. */
Bytes nested_live_stack_movie(bool branching = false, bool selected = false)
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
    const unsigned char middle_init[] = {0xd0, 0x24, 20, 0x61, 5, 0x24, 6, 0xd0, 0x25};
    append(middle, middle_init);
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
bool verify_nested_live_stack(bool require, bool branching = false, bool selected = false)
{
    const Bytes swf = nested_live_stack_movie(branching, selected);
    const Outcome base = play(swf, Modes[0], 0);
    const char *const answers[] = {selected ? "490743" : "981476", selected ? "490743" : "981476",
        selected ? "490753" : "20"};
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
            (!probe.entered_inline || !probe.field.collected || !full_sliced_field_doses(probe.field, 1) ||
             probe.field.first <= 20 || probe.field.first >= 490020)))
        {
            std::fprintf(stderr, "nested live stack mode %d status %d work %lu/%lu regions %lu first %.0f inline %d\n",
                Modes[mode], out.status, out.work, base.work, out.regions, probe.field.first, probe.entered_inline);
            return false;
        }
        if (require && mode == 2)
        {
            SlicedFieldProbe canceled = SlicedFieldProbe();
            canceled.work.cancel_at = probe.field.work.resumed[0];
            const Outcome stopped = play(swf, Modes[mode], 0, install_sliced_field_probe, &canceled);
            if (stopped.status != FVM_ERROR || stopped.work != canceled.work.cancel_at ||
                canceled.last != probe.field.first || !stopped.lines.empty())
            {
                return false;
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
