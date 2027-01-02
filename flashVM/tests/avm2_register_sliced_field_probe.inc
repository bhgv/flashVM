/* Copyright (c) 2027 bhgv
 * [GC:] EN: Observe the guest work and rooted field effects of sliced methods.
 * RU: Наблюдать гостевую работу и записи удерживаемых полей методов с порциями.
 */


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
    bool collect; /* Run one owner collection at the first captured machine boundary. */
    bool collected; /* A collection completed with the current activation rooted. */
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
    if (status == FVM_OK && probe.collect && !probe.collected && previous == 0 && probe.work.samples == 1)
    {
        const FVM_Result collected = fvm_gc_collect(&context, 0);
        probe.collected = collected == FVM_OK;
        return collected;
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
