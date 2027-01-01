/* Copyright (c) 2027 bhgv
 * EN: Check complete and suspended native returns from general AVM2 loops.
 * RU: Проверить полные и приостановленные машинные возвраты из общих циклов AVM2.
 */


/* EN: Visit the body first through the backward edge. Each visit reduces
 * remaining by 2 + (remaining & 1). Copy it to the seed only on a match.
 * RU: Впервые войти в тело через обратное ребро. На каждом проходе
 * вычесть 2 + (remaining & 1). Переписать seed только при совпадении. */
Bytes general_return_movie(double remaining, double match)
{
    const unsigned char pools[] = {16, 0, 46, 0, 0, 0, 3};
    Bytes abc(pools, pools + sizeof(pools));
    number(abc, remaining);
    number(abc, match);
    abc.push_back(3);
    string(abc, "trace");
    string(abc, "Number");
    const unsigned char tables[] = {2, 0x16, 0, 0, 3, 7, 1, 1, 7, 1, 2,
        2, 0, 0, 0, 0, 3, 2, 2, 2, 2, 0, 0, 0, 0, 1, 0, 0, 2};
    append(abc, tables);
    const unsigned char entry[] = {0xd0, 0x30, 0x5d, 1, 0xd0,
        0x2f, 1, 0x2f, 2, 0x24, 90, 0x44, 1, 3, 0x4f, 1, 1, 0x47};
    body(abc, 0, 5, 1, 0, 1, entry, sizeof(entry));

    const unsigned char setup[] = {0xd0, 0x30, 0x24, 0, 0x63, 4};
    Bytes code(setup, setup + sizeof(setup));
    const size_t first_test = branch(code, 0x10);
    const size_t head = code.size();
    const unsigned char equal[] = {0xd1, 0xd2}; /* remaining, match */
    append(code, equal);
    const size_t skip_store = branch(code, 0x14); /* ifne */
    const unsigned char store[] = {0xd1, 0xd7}; /* seed = remaining */
    append(code, store);
    link(code, skip_store, code.size());
    const unsigned char visit[] = {0xd1, 0xd1, 0x24, 1, 0xa8, 0x24, 2, 0xc5, 0xc6, 0xd5,
        0xc2, 4}; /* remaining -= 2 + (remaining & 1); ++visits */
    append(code, visit);
    link(code, first_test, code.size());
    const unsigned char test[] = {0xd1, 0x24, 0};
    append(code, test);
    link(code, branch(code, 0x17), head); /* ifgt */
    const unsigned char result[] = {0xd3, 0x62, 4, 0xc5, 0x48}; /* return seed + visits */
    append(code, result);
    body(abc, 1, 3, 5, 0, 1, &code[0], code.size());
    return movie(abc, 0);
}


/* EN: Compare the halt, trace and exact amount charged at a guest cutoff.
 * RU: Сверить остановку, trace и точное число команд на гостевом лимите. */
bool general_same_outcome(const Outcome &reference, const Outcome &actual)
{
    return actual.status == reference.status && actual.work == reference.work &&
        actual.lines == reference.lines && actual.error == reference.error;
}


/* EN: Capture the work charged by the first native passage with an idle host probe.
 * RU: Измерить работу первого машинного прохода через пустой запрос хоста. */
struct GeneralReturnProbe
{
    FVM_Context *context; /* Context owning the work counters. */
    unsigned long before; /* Work at the last observation before native entry. */
    unsigned long resumed; /* Work at the first observation after native execution. */
};


/* EN: Record the first register checkpoint after the full-method gate advances.
 * RU: Записать первую регистровую контрольную точку после прохода участка метода. */
FVM_Result observe_general_return(void *data, bool &)
{
    GeneralReturnProbe &probe = *static_cast<GeneralReturnProbe *>(data);
    if (!probe.context->execution_mode.abc_register_regions)
    {
        probe.before = probe.context->avm1_steps;
    }
    else if (!probe.resumed)
    {
        probe.resumed = probe.context->avm1_steps;
    }
    return FVM_OK;
}


/* EN: Enable checkpoints without arming a breakpoint or changing execution.
 * RU: Включить контрольные точки без останова и изменения исполнения. */
FVM_Result install_general_return_probe(FVM_Context *context, void *data)
{
    static_cast<GeneralReturnProbe *>(data)->context = context;
    fvm_debug_set_checkpoint_probe(context, observe_general_return, data);
    return FVM_OK;
}


/* EN: Compare every short-loop cutoff through both sides of the conditional store.
 * RU: Сверить все отсечки короткого цикла по обе стороны от условной записи. */
bool verify_short_general_return(bool require)
{
    const Bytes swf = general_return_movie(11, 8);
    const Outcome base = play(swf, Modes[0], 0);
    if (base.status != FVM_OK || base.lines != std::vector<std::string>(1, "13"))
    {
        std::fprintf(stderr, "short general return status %d work %lu\n", base.status, base.work);
        return false;
    }
    for (unsigned long cutoff = 0; cutoff <= base.work; ++cutoff)
    {
        const Outcome reference = cutoff ? play(swf, Modes[0], cutoff) : base;
        for (size_t mode = 1; mode < sizeof(Modes) / sizeof(*Modes); ++mode)
        {
            const Outcome out = play(swf, Modes[mode], cutoff);
            const unsigned long entries = 3; /* Script, method and one region through the return. */
            if (!general_same_outcome(reference, out) ||
                (require && !cutoff && mode == 2 && (out.regions != 1 || out.native != entries)))
            {
                std::fprintf(stderr, "short general return cutoff %lu mode %d work %lu/%lu status %d/%d native %lu regions %lu\n",
                    cutoff, Modes[mode], out.work, reference.work, out.status, reference.status, out.native, out.regions);
                return false;
            }
        }
    }
    return true;
}


/* EN: Run beyond one slice. The returned sum detects restoration of visits
 * and either the value written in the first slice or the untouched argument.
 * RU: Исполнить больше одной порции. Возвращаемая сумма проверяет перенос
 * счётчика посещений и записанного в первой порции либо исходного аргумента. */
bool verify_long_general_return(double match, const char *answer, bool require)
{
    const Bytes swf = general_return_movie(2000, match);
    const Outcome base = play(swf, Modes[0], 0);
    if (base.status != FVM_OK || base.lines != std::vector<std::string>(1, answer) ||
        base.work <= FVM_AVM2_REGISTER_POLL_WORK)
    {
        std::fprintf(stderr, "long general return match %.0f status %d work %lu\n", match, base.status, base.work);
        return false;
    }
    for (size_t mode = 1; mode < sizeof(Modes) / sizeof(*Modes); ++mode)
    {
        GeneralReturnProbe probe = GeneralReturnProbe();
        const Outcome out = play(swf, Modes[mode], 0, install_general_return_probe, &probe);
        const unsigned long reserve = 32; /* More than one full traversal of either loop path. */
        const bool bounded = probe.before && probe.resumed > probe.before && probe.resumed < base.work &&
            probe.resumed - probe.before >= FVM_AVM2_REGISTER_POLL_WORK - reserve &&
            probe.resumed - probe.before <= FVM_AVM2_REGISTER_POLL_WORK;
        if (!general_same_outcome(base, out) || (require && mode == 2 && (!out.regions || !bounded)))
        {
            std::fprintf(stderr, "long general return match %.0f mode %d work %lu/%lu status %d/%d regions %lu checkpoint %lu..%lu\n",
                match, Modes[mode], out.work, base.work, out.status, base.status, out.regions, probe.before, probe.resumed);
            return false;
        }
    }
    return true;
}


/* EN: Check both ordinary and observed exits from the general loop graph.
 * RU: Проверить обычные и наблюдаемые выходы из графа общего цикла. */
bool verify_general_returns(bool require)
{
    return verify_short_general_return(require) &&
        verify_long_general_return(1998, "2998", require) &&
        verify_long_general_return(1, "1090", require);
}
