/* Copyright (c) 2027 bhgv
 * EN: Check a nested numeric field loop inside a method with ordinary bytecode.
 * RU: Проверить вложенный цикл с полем внутри метода со штатным байткодом.
 */


/* EN: Add one to this.value three times on each odd outer iteration.
 * A later allocation keeps this from becoming a full scalar method.
 * RU: Прибавить единицу к this.value трижды на нечётной внешней итерации.
 * Следующее выделение памяти оставляет в методе штатный байткод. */
Bytes nested_field_body()
{
    const unsigned char setup[] = {0xd0, 0x30, 0xd2, 0x63, 4};
    Bytes code(setup, setup + sizeof(setup));
    const size_t outer = code.size();
    const unsigned char inner_count[] = {0x24, 3, 0xd6};
    append(code, inner_count);
    const size_t inner = code.size();
    const unsigned char parity[] = {0x62, 4, 0x24, 1, 0xa8};
    append(code, parity);
    const size_t skip = branch(code, 0x12);
    const unsigned char update[] = {0xd0, 0x2a, 0x66, 5, 0x24, 1, 0xa0, 0x61, 5};
    append(code, update);
    link(code, skip, code.size());
    const unsigned char step[] = {0xc3, 2, 0xd2};
    append(code, step);
    link(code, branch(code, 0x11), inner);
    const unsigned char outer_step[] = {0xc3, 4, 0x62, 4};
    append(code, outer_step);
    link(code, branch(code, 0x11), outer);
    const unsigned char result[] = {0x56, 0, 0x29, 0xd0, 0x66, 5, 0x48};
    append(code, result);
    return code;
}


/* EN: Require one native loop in the small case and compare subsequent
 * guards, budget exits and numeric field writes in the long case.
 * RU: Потребовать один машинный цикл в малом примере и сверить проверки,
 * выходы по бюджету и изменения числового поля в длинном. */
bool verify_nested_fields(bool require)
{
    const Bytes run = nested_field_body();
    const Bytes small = sliced_field_movie(SlicedOneField, false, 1, 9, &run);
    const Bytes large = sliced_field_movie(SlicedOneField, false, 1, 2000, &run);
    const char *answers[] = {"25", "25", "20"};
    const std::vector<std::string> expected(answers, answers + 3);
    const unsigned long cutoffs[] = {0, 150, FVM_AVM2_REGISTER_POLL_WORK + 16,
        FVM_AVM2_REGISTER_POLL_WORK * 2 + 60};
    for (size_t test = 0; test < sizeof(cutoffs) / sizeof(*cutoffs); ++test)
    {
        const Bytes &swf = test ? large : small;
        const unsigned long limit = cutoffs[test];
        const Outcome baseline = play(swf, Modes[0], limit);
        if (test ? (baseline.status != FVM_ERROR || baseline.work != limit) :
            (baseline.status != FVM_OK || baseline.lines != expected))
        {
            return false;
        }
        for (size_t mode = 1; mode < sizeof(Modes) / sizeof(*Modes); ++mode)
        {
            const Outcome out = play(swf, Modes[mode], limit);
            const unsigned long wrappers_and_loop = 6;
            if (!general_same_outcome(baseline, out) ||
                (!test && require && mode == 2 && out.native - out.regions != wrappers_and_loop))
            {
                std::fprintf(stderr, "nested field mode %d limit %lu work %lu/%lu native %lu regions %lu\n",
                    Modes[mode], limit, out.work, baseline.work, out.native, out.regions);
                return false;
            }
        }
    }
    const char *rebound[] = {"3110.5", "3110.5", "20"};
    const std::vector<std::string> after_mutation(rebound, rebound + 3);
    const Outcome complete = play(large, Modes[0], 0);
    for (size_t mode = 0; mode < sizeof(Modes) / sizeof(*Modes); ++mode)
    {
        SlicedFieldProbe probe = SlicedFieldProbe();
        probe.mutate = probe.fractional = true;
        const Outcome out = play(large, Modes[mode], 0, install_sliced_field_probe, &probe);
        if (!probe.changed || out.status != FVM_OK || out.lines != after_mutation || out.work != complete.work)
        {
            std::fprintf(stderr, "nested field rebind mode %d status %d work %lu/%lu\n",
                Modes[mode], out.status, out.work, complete.work);
            return false;
        }
    }
    return true;
}
