/* Copyright (c) 2027 bhgv
 * EN: Check numeric field effects across re-entered AVM2 methods.
 * RU: Проверить изменения числовых полей при повторных входах в методы AVM2.
 */


/* EN: Select direct field accesses or an inlined method for the update.
 * RU: Выбрать прямой доступ к полям либо встроенный метод для обновления. */
enum SlicedFieldWrite
{
    SlicedOneField, /* Only this.value is accessed inside the method. */
    SlicedAliasedFields, /* Access this.value and the typed receiver's value. */
    SlicedLinearCall, /* Update this.value in a straight-line void method. */
    SlicedNullCall, /* Catch the failure of a call on a null typed argument. */
    SlicedBranchCall /* Update this.value by an amount chosen in the void method. */
};


/* EN: Write through the callee's receiver, with an optional choice of amount.
 * RU: Записать поле получателя, при необходимости выбрав величину изменения. */
Bytes sliced_field_callee(bool branching)
{
    const unsigned char scope[] = {0xd0, 0x30};
    Bytes code(scope, scope + sizeof(scope));
    if (branching)
    {
        const unsigned char compare[] = {0xd1, 0x24, 0};
        append(code, compare);
        const size_t high = branch(code, 0x17);
        const unsigned char one[] = {0x24, 1, 0xd5};
        append(code, one);
        const size_t join = branch(code, 0x10);
        link(code, high, code.size());
        const unsigned char two[] = {0x24, 2, 0xd5};
        append(code, two);
        link(code, join, code.size());
    }
    const unsigned char update[] = {0xd0, 0x2a, 0x66, 5, 0xd1, 0xa0, 0x61, 5, 0x47};
    append(code, update);
    return code;
}


/* EN: Count down by 2 + (remaining & 1), with a field update only on a
 * selected visit. Return the final field or the sum of both field views.
 * RU: Вычитать 2 + (remaining & 1), меняя поле только на выбранном проходе.
 * Вернуть итог поля либо сумму значений двух полей. */
Bytes sliced_field_body(SlicedFieldWrite shape)
{
    const unsigned char initial[] = {0xd0, 0x30, 0xd2, 0x63, 4};
    Bytes code(initial, initial + sizeof(initial));
    const size_t first_test = branch(code, 0x10);
    const size_t head = code.size();
    const unsigned char parity[] = {0x62, 4, 0xd3, 0xa8};
    append(code, parity);
    const size_t skip = branch(code, 0x12);
    if (shape == SlicedLinearCall)
    {
        const unsigned char call[] = {0xd0, 0x24, 1, 0x4f, 6, 1};
        append(code, call);
    }
    else if (shape == SlicedBranchCall)
    {
        const unsigned char call[] = {0xd0, 0x62, 4, 0x24, 4, 0xa8, 0x4f, 6, 1};
        append(code, call);
    }
    else
    {
        const unsigned char own[] = {0xd0, 0x2a, 0x66, 5, 0x24, 1, 0xa0, 0x61, 5};
        append(code, own);
    }
    if (shape != SlicedOneField)
    {
        const unsigned char other[] = {0xd1, 0xd0, 0x66, 5, 0x24, 2, 0xa0, 0x61, 5};
        append(code, other);
    }
    link(code, skip, code.size());
    const unsigned char advance[] = {0x62, 4, 0x62, 4, 0x24, 1, 0xa8, 0x24, 2, 0xc5, 0xc6, 0x63, 4};
    append(code, advance);
    link(code, first_test, code.size());
    const unsigned char test[] = {0x62, 4, 0x24, 0};
    append(code, test);
    link(code, branch(code, 0x17), head);
    const unsigned char result[] = {0xd0, 0x66, 5};
    append(code, result);
    if (shape != SlicedOneField)
    {
        const unsigned char add[] = {0xd1, 0x66, 5, 0xa0};
        append(code, add);
    }
    code.push_back(0x48);
    return code;
}


/* EN: Construct one or two typed receivers, publish a watched script slot,
 * invoke the method and read the actual fields again through ordinary ABC.
 * With indexed, pass [5] as the second argument of custom_run. A custom bump
 * can use a third local for its loop counter.
 * RU: Создать один или два типизированных экземпляра, опубликовать слот
 * наблюдения, вызвать метод и перечитать настоящие поля через обычный ABC.
 * При indexed передать [5] вторым аргументом custom_run. Свой bump может
 * использовать третий локальный слот для счётчика цикла. */
Bytes sliced_field_movie(SlicedFieldWrite shape, bool alias, unsigned int mask, double remaining,
                         const Bytes *custom_run = 0, bool indexed = false, const Bytes *custom_bump = 0)
{
    const unsigned char pools[] = {16, 0, 46, 0, 0, 0, 2};
    Bytes abc(pools, pools + sizeof(pools));
    number(abc, remaining);
    const char *names[] = {"Object", "SlicedCounter", "trace", "Number", "value", "bump", "run", "watched"};
    u30(abc, sizeof(names) / sizeof(*names) + (indexed ? 2 : 1));
    for (size_t i = 0; i < sizeof(names) / sizeof(*names); ++i)
    {
        string(abc, names[i]);
    }
    if (indexed)
    {
        string(abc, "Array");
        const unsigned char indexed_spaces[] = {2, 0x16, 0, 2, 1, 1, 11};
        append(abc, indexed_spaces);
    }
    else
    {
        const unsigned char spaces[] = {2, 0x16, 0, 1, 9};
        append(abc, spaces);
    }
    for (unsigned char i = 1; i < 9; ++i)
    {
        const unsigned char name[] = {7, 1, i};
        append(abc, name);
    }
    if (indexed)
    {
        const unsigned char extra_names[] = {7, 1, 9, 0x1b, 1}; /* Array and public runtime key. */
        append(abc, extra_names);
    }
    const unsigned char methods[] = {5, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
        1, 0, 4, 0, 0, 3, 4, 2, static_cast<unsigned char>(indexed ? 9 : 4), 4, 0, 0};
    append(abc, methods);
    const unsigned char traits[] = {
        0, 1, 2, 1, 1, 0, 2, 3,
        5, 0, 1, 4, 0, 6, 1, 0, 3, 7, 1, 0, 4,
        1, 0, 1, 0, 2, 2, 4, 1, 0, 8, 0, 2, 2, 0,
        5
    };
    append(abc, traits);
    const unsigned char create[] = {0xd0, 0x30, 0xd0, 0x60, 1, 0x2a, 0x30, 0x58, 0, 0x1d, 0x68, 2,
        0x60, 2, 0x42, 0, 0xd5};
    Bytes entry(create, create + sizeof(create));
    if (alias)
    {
        const unsigned char copy[] = {0xd1, 0xd6};
        append(entry, copy);
    }
    else
    {
        const unsigned char other[] = {0x60, 2, 0x42, 0, 0xd6, 0xd2, 0x24, 20, 0x61, 5};
        append(entry, other);
    }
    const unsigned char watched[] = {0xd0, 0xd1, 0x61, 8};
    append(entry, watched);
    if (shape == SlicedNullCall)
    {
        /* EN: Catch only the run call. Trace the field after the failed
         * nested dispatch. A normal return deliberately produces no trace.
         * RU: Перехватить исключение только из run. Вывести поле после
         * отказа вложенного вызова. Нормальный возврат оставляет trace пустым. */
        const unsigned char arguments[] = {0xd1, 0x20, 0x2f, 1, 0x24, static_cast<unsigned char>(mask)};
        append(entry, arguments);
        const unsigned char start = static_cast<unsigned char>(entry.size());
        const unsigned char invoke[] = {0x4f, 7, 3};
        append(entry, invoke);
        const unsigned char end = static_cast<unsigned char>(entry.size());
        entry.push_back(0x47);
        const unsigned char target = static_cast<unsigned char>(entry.size());
        const unsigned char caught[] = {0x29, 0xd0, 0x30, 0x5d, 3, 0xd1, 0x66, 5, 0x4f, 3, 1, 0x47};
        append(entry, caught);
        body(abc, 0, 4, 3, 0, 2, &entry[0], entry.size());
        const unsigned char handler[] = {start, end, target, 0, 0};
        abc[abc.size() - 2] = 1;
        abc.insert(abc.end() - 1, handler, handler + sizeof(handler));
    }
    else
    {
        const unsigned char arguments[] = {0x5d, 3, 0xd1, 0xd2};
        append(entry, arguments);
        if (indexed)
        {
            const unsigned char array[] = {0x24, 5, 0x56, 1}; /* items = [5] */
            append(entry, array);
        }
        else
        {
            const unsigned char count[] = {0x2f, 1};
            append(entry, count);
        }
        entry.push_back(mask <= 127 ? 0x24 : 0x25); /* pushbyte or pushshort */
        u30(entry, mask);
        const unsigned char invoke[] = {0x46, 7, 3, 0x4f, 3, 1,
            0x5d, 3, 0xd1, 0x66, 5, 0x4f, 3, 1, 0x5d, 3, 0xd2, 0x66, 5, 0x4f, 3, 1, 0x47};
        append(entry, invoke);
        body(abc, 0, 5, 3, 0, 2, &entry[0], entry.size());
    }

    const unsigned char empty[] = {0x47};
    const unsigned char ctor[] = {0xd0, 0x49, 0, 0xd0, 0x24, 10, 0x61, 5, 0x47};
    body(abc, 1, 0, 1, 2, 2, empty, sizeof(empty));
    body(abc, 2, 2, 1, 3, 3, ctor, sizeof(ctor));
    const Bytes bump = custom_bump ? *custom_bump : sliced_field_callee(shape == SlicedBranchCall);
    body(abc, 3, 3, custom_bump ? 3 : 2, 3, 4, &bump[0], bump.size());
    const Bytes run = custom_run ? *custom_run : sliced_field_body(shape);
    body(abc, 4, indexed ? 4 : 3, indexed ? 6 : 5, 3, 4, &run[0], run.size());
    return movie(abc, 0, false, 10);
}


const unsigned long SlicedFieldPassSlack = 64; /* More than one guarded path through the body and its callee. */
const size_t SlicedFieldWatched = 2; /* Fixed script slot containing the first receiver. */


/* [GC:] EN: Observe a field held by the script at the same checkpoints as the native work.
 * RU: Наблюдать поле удерживаемого скриптом объекта на контрольных точках машинного пути. */
struct SlicedFieldProbe
{
    GeneralReturnProbe work; /* Host checkpoint work samples. */
    bool mutate; /* Change the field once after warm execution starts. */
    bool fractional; /* Break a guarded Int32 representation on purpose. */
    bool changed; /* The host wrote the actual typed slot. */
    double first; /* Published field at the first qualifying checkpoint. */
    double second; /* Published field at the second machine checkpoint. */
    double last; /* Published field at the most recent checkpoint. */
    bool loop_gate; /* Sample individual loop-gate entries as well as whole methods. */
    unsigned long previous_work; /* Work at the preceding checkpoint. */
    unsigned long previous_native; /* Native entries at the preceding checkpoint. */
};


/* [GC:] EN: Read the typed slot from the active rooted script. Make an owner
 * write at the selected checkpoint, then let the same method resume.
 * RU: Прочитать типизированный слот удерживаемого скрипта. В выбранной
 * контрольной точке записать поле у владельца и продолжить тот же метод. */
FVM_Result sliced_field_checkpoint(void *data, bool &pause)
{
    SlicedFieldProbe &probe = *static_cast<SlicedFieldProbe *>(data);
    FVM_Context &context = *probe.work.context;
    const size_t previous = probe.work.samples;
    FVM_Result status = FVM_OK;
    if (probe.loop_gate)
    {
        const unsigned long work = context.avm1_steps;
        const unsigned long native = context.execution_mode.stats.native_entries;
        const unsigned long dose = work - probe.previous_work;
        if (native == probe.previous_native + 1 && dose >= FVM_AVM2_REGISTER_POLL_WORK - SlicedFieldPassSlack &&
            dose <= FVM_AVM2_REGISTER_POLL_WORK && probe.work.samples < GeneralReturnDoses)
        {
            probe.work.resumed[probe.work.samples++] = work;
        }
        else if (!probe.work.samples)
        {
            probe.work.before = work;
        }
        probe.previous_work = work;
        probe.previous_native = native;
    }
    else
    {
        status = observe_general_return(&probe.work, pause);
    }
    const bool mutate_now = probe.mutate && !probe.changed && context.avm1_steps >= FVM_AVM2_REGISTER_POLL_WORK;
    if (!mutate_now && previous == probe.work.samples && !probe.work.canceled)
    {
        return status;
    }

    FVM_AVM2Movie *const movie = fvm_avm2_domain_plan(context.avm2_calling_movie);
    if (!movie || movie->entries.empty() ||
        movie->entries[0].state.values.size() <= SlicedFieldWatched || movie->fields.size() != 1)
    {
        return FVM_ERROR;
    }
    const FVM_Value &receiver = movie->entries[0].state.values[SlicedFieldWatched];
    const fvm_avm2::Instance watched = fvm_avm2::instance(*movie, receiver);
    const FVM_Value *const slot = watched.storage ? fvm_avm2::stored_number_field(*watched.storage, 0) : 0;
    if (!slot)
    {
        return FVM_ERROR;
    }
    const double current = slot->number;
    if (!previous)
    {
        probe.first = current;
    }
    if (previous == 1 && probe.work.samples == 2)
    {
        probe.second = current;
    }
    probe.last = current;
    if (mutate_now)
    {
        FVM_Value changed;
        fvm_value_number(&changed, current + (probe.fractional ? 100.5 : 100.0));
        fvm_avm2::restore_field(watched.storage, 0, changed);
        probe.changed = true;
    }
    return status;
}


/* EN: Attach the observer without enabling diagnostic fallback.
 * RU: Подключить наблюдателя без перехода к диагностическому исполнению. */
FVM_Result install_sliced_field_probe(FVM_Context *context, void *data)
{
    SlicedFieldProbe &probe = *static_cast<SlicedFieldProbe *>(data);
    probe.work.context = context;
    fvm_debug_set_checkpoint_probe(context, sliced_field_checkpoint, data);
    return FVM_OK;
}


/* EN: Require consecutive bounded doses including all inlined call work.
 * RU: Потребовать последовательные ограниченные порции со всей работой вызовов. */
bool full_sliced_field_doses(const SlicedFieldProbe &probe, size_t count)
{
    if (!probe.work.before || probe.work.samples < count)
    {
        return false;
    }
    unsigned long previous = probe.work.before;
    for (size_t i = 0; i < count; ++i)
    {
        const unsigned long next = probe.work.resumed[i];
        if (next <= previous || next - previous > FVM_AVM2_REGISTER_POLL_WORK ||
            next - previous < FVM_AVM2_REGISTER_POLL_WORK - SlicedFieldPassSlack)
        {
            return false;
        }
        previous = next;
    }
    return true;
}


/* EN: Compare the returned result, both actual fields and the entire guest charge.
 * RU: Сверить возврат, оба фактических поля и полное число гостевых команд. */
bool verify_sliced_field_trace(SlicedFieldWrite shape, bool alias, unsigned char mask, bool mutate,
                               const char *result, const char *own, const char *other, bool require)
{
    const Bytes swf = sliced_field_movie(shape, alias, mask, 2000);
    const char *const answers[] = {result, own, other};
    const std::vector<std::string> expected(answers, answers + sizeof(answers) / sizeof(*answers));
    Outcome reference = Outcome();
    for (size_t mode = 0; mode < sizeof(Modes) / sizeof(*Modes); ++mode)
    {
        SlicedFieldProbe probe = SlicedFieldProbe();
        probe.mutate = mutate;
        const Outcome out = play(swf, Modes[mode], 0, install_sliced_field_probe, &probe);
        if (!mode)
        {
            reference = out;
        }
        const unsigned long wrappers = alias ? 4 : 5; /* Script, class, constructor(s) and returning method. */
        const bool resumed = full_sliced_field_doses(probe, 2) && out.regions >= 4 &&
            out.native == wrappers + out.regions && probe.work.resumed[1] < out.work;
        const bool visible = mask ? probe.first > 10 && probe.last > probe.first :
            probe.first == 10 && probe.last == 10;
        if (out.status != FVM_OK || out.lines != expected || out.work != reference.work || probe.changed != mutate ||
            (require && mode == 2 && (!resumed || !visible)))
        {
            std::fprintf(stderr, "sliced field shape %d alias %d mask %u mode %d work %lu/%lu status %d native %lu regions %lu field %.0f..%.0f\n",
                shape, alias, static_cast<unsigned int>(mask), Modes[mode], out.work, reference.work, out.status,
                out.native, out.regions, probe.first, probe.last);
            return false;
        }
    }
    return true;
}


/* EN: Count the writes made by the raw branch fixture before the specified
 * back edge. Its successive visits skip, add two, skip and add one.
 * RU: Сосчитать записи теста с ветвлением до заданного обратного ребра.
 * Последовательные проходы пропускают запись, прибавляют два, пропускают и прибавляют один. */
double sliced_branch_field_after(unsigned long before, unsigned long checkpoint)
{
    const unsigned long prefix = 6; /* Copy the counter, jump and run the first test. */
    const unsigned long skip = 15; /* Selection, counter update and test. */
    const unsigned long high = 40; /* Selected write through the high callee arm. */
    const unsigned long low = 41; /* Selected write through the low callee arm. */
    const unsigned long cycle = skip + high + skip + low;
    if (checkpoint < before + prefix)
    {
        return -1;
    }
    const unsigned long work = checkpoint - before - prefix;
    const unsigned long tail = work % cycle;
    if (tail != 0 && tail != skip && tail != skip + high && tail != skip + high + skip)
    {
        return -1;
    }
    return 10 + 3 * static_cast<double>(work / cycle) + (tail >= skip + high ? 2 : 0);
}


/* EN: Exercise an exhausted re-entry budget, a second partial dose and cancellation.
 * RU: Проверить исчерпанный бюджет повторного входа, вторую неполную порцию и отмену. */
bool verify_sliced_field_limits(bool require)
{
    const Bytes swf = sliced_field_movie(SlicedBranchCall, false, 2, 2000);
    SlicedFieldProbe full = SlicedFieldProbe();
    const Outcome complete = play(swf, Modes[2], 0, install_sliced_field_probe, &full);
    if (complete.status != FVM_OK || (require && !full_sliced_field_doses(full, 2)))
    {
        return false;
    }
    const unsigned long near = full_sliced_field_doses(full, 1) ?
        full.work.resumed[0] + 1 : FVM_AVM2_REGISTER_POLL_WORK + 80;
    const unsigned long cutoffs[] = {near, near + 960};
    for (size_t test = 0; test < sizeof(cutoffs) / sizeof(*cutoffs); ++test)
    {
        const unsigned long limit = cutoffs[test];
        const Outcome expected = play(swf, Modes[0], limit);
        if (expected.status == FVM_OK || expected.work != limit || !expected.lines.empty())
        {
            return false;
        }
        for (size_t mode = 1; mode < sizeof(Modes) / sizeof(*Modes); ++mode)
        {
            SlicedFieldProbe probe = SlicedFieldProbe();
            const Outcome out = play(swf, Modes[mode], limit, install_sliced_field_probe, &probe);
            const bool first_dose = probe.work.samples && probe.work.before &&
                probe.work.resumed[0] >= probe.work.before + FVM_AVM2_REGISTER_POLL_WORK - 2 * SlicedFieldPassSlack &&
                probe.work.resumed[0] <= limit;
            const bool resumed = first_dose &&
                probe.first == sliced_branch_field_after(probe.work.before, probe.work.resumed[0]) &&
                (!test || (full_sliced_field_doses(probe, 1) && out.regions >= 2 && probe.work.samples >= 2 &&
                    probe.work.resumed[1] <= limit && probe.second > probe.first &&
                    probe.second == sliced_branch_field_after(probe.work.before, probe.work.resumed[1])));
            if (!general_same_outcome(expected, out) || (require && mode == 2 && !resumed))
            {
                std::fprintf(stderr, "sliced field cutoff %lu mode %d work %lu/%lu status %d/%d regions %lu field %.0f..%.0f checkpoint %lu..%lu..%lu\n",
                    limit, Modes[mode], out.work, expected.work, out.status, expected.status,
                    out.regions, probe.first, probe.last, probe.work.before, probe.work.resumed[0], probe.work.resumed[1]);
                return false;
            }
        }
    }
    for (size_t mode = 0; mode < sizeof(Modes) / sizeof(*Modes); ++mode)
    {
        SlicedFieldProbe probe = SlicedFieldProbe();
        probe.work.cancel_at = GeneralReturnRequest;
        const Outcome out = play(swf, Modes[mode], 0, install_sliced_field_probe, &probe);
        const bool canceled = probe.work.canceled >= probe.work.cancel_at &&
            out.work == probe.work.canceled && out.status == FVM_ERROR && out.lines.empty() &&
            probe.last > 10 && probe.last < 760;
        const bool native = full_sliced_field_doses(probe, 2) &&
            probe.work.canceled == probe.work.resumed[1] && probe.last > probe.first && out.regions == 2 &&
            probe.last == sliced_branch_field_after(probe.work.before, probe.work.canceled);
        if (!canceled || (require && mode == 2 && !native))
        {
            std::fprintf(stderr, "sliced field cancel mode %d work %lu stop %lu status %d regions %lu value %.0f\n",
                Modes[mode], out.work, probe.work.canceled, out.status, out.regions, probe.last);
            return false;
        }
    }
    return true;
}


/* EN: Accept native field writes, aliases, skipped paths and observer changes.
 * RU: Проверить машинные записи полей, ссылки на один объект, пропуски и записи наблюдателя. */
bool verify_sliced_fields(bool require)
{
    return verify_sliced_field_trace(SlicedOneField, false, 2, true, "610", "610", "20", require) &&
        verify_sliced_field_trace(SlicedOneField, false, 0, false, "10", "10", "20", require) &&
        verify_sliced_field_trace(SlicedAliasedFields, true, 2, false, "3020", "1510", "1510", require) &&
        verify_sliced_field_trace(SlicedLinearCall, false, 2, false, "1022", "510", "512", require) &&
        verify_sliced_field_trace(SlicedBranchCall, false, 2, false, "1522", "760", "762", require) &&
        verify_sliced_field_limits(require);
}
