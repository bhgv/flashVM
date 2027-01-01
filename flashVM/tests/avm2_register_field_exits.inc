/* Copyright (c) 2027 bhgv
 * EN: Check complete field returns and fallback to a real caller catch.
 * RU: Проверить возврат с записью полей и переход к обработчику исключений.
 */


/* EN: Add one to the positional slot, then call bump(1) on the argument.
 * With a shared instance the final read must observe both effects. The
 * optional padding contributes to guest work even though it emits no code.
 * RU: Увеличить позиционный слот и вызвать bump(1) у аргумента. Для одного
 * экземпляра последнее чтение должно видеть обе записи. Пустые команды
 * padding учитываются в бюджете даже без выпуска машинных инструкций. */
Bytes field_exit_body(size_t padding)
{
    Bytes code(padding, 0x02);
    const unsigned char update[] = {0xd0, 0x2a, 0x6c, 1, 0x24, 1, 0xa0, 0x6d, 1};
    const unsigned char call[] = {0xd1, 0x24, 1, 0x4f, 6, 1};
    const unsigned char result[] = {0xd0, 0x6c, 1, 0x48};
    append(code, update);
    append(code, call);
    append(code, result);
    return code;
}


/* EN: Check both sides of the work cap, including the inlined method.
 * A null argument fails entry before either effect. The original handler
 * then sees exactly one increment before dispatch raises an exception.
 * RU: Проверить обе стороны лимита с учётом встроенного метода. При null
 * машинный вход отклоняется до записей. Штатный обработчик видит ровно
 * одно увеличение перед исключением при вызове. */
bool verify_field_exits(bool require)
{
    const size_t path = 12 + 9; /* Twelve caller instructions and nine in bump. */
    for (size_t scenario = 0; scenario < 3; ++scenario)
    {
        const bool caught = scenario == 2;
        const size_t padding = caught ? 0 : FVM_AVM2_REGISTER_POLL_WORK - path + scenario;
        const Bytes run = field_exit_body(padding);
        const Bytes swf = sliced_field_movie(caught ? SlicedNullCall : SlicedLinearCall, true, 0, 1, &run);
        const Outcome base = play(swf, Modes[0], 0);
        const std::vector<std::string> expected(caught ? 1 : 3, caught ? "11" : "12");
        for (size_t mode = 1; mode < sizeof(Modes) / sizeof(*Modes); ++mode)
        {
            const Outcome out = play(swf, Modes[mode], 0);
            const bool inlined = out.regions == 1 && out.native - out.regions == 4;
            if (base.status != FVM_OK || base.lines != expected || !general_same_outcome(base, out) ||
                (require && mode == 2 && !caught && inlined != (scenario == 0)))
            {
                std::fprintf(stderr, "field exit %lu mode %d status %d/%d work %lu/%lu native %lu regions %lu first %s\n",
                    static_cast<unsigned long>(scenario), Modes[mode], out.status, base.status, out.work, base.work,
                    out.native, out.regions, base.lines.empty() ? "" : base.lines.front().c_str());
                return false;
            }
        }
    }
    return true;
}


/* EN: Add one as Int32 to a Number slot in each of 1000 visits. A host
 * write adds 100.5 between passages. The next word guard must reject the
 * fraction, and ABC must perform the conversion once at the saved PC.
 * RU: На каждом из 1000 проходов увеличить поле Number через сложение Int32.
 * Хост добавляет 100,5 между порциями. Проверка слова отклоняет дробь,
 * а ABC выполняет преобразование один раз с сохранённой позиции. */
bool verify_field_rebind(bool require)
{
    const unsigned char init[] = {0xd0, 0x30, 0xd2, 0x63, 4};
    Bytes code(init, init + sizeof(init));
    const size_t first_test = branch(code, 0x10);
    const size_t head = code.size();
    const unsigned char update[] = {0xd0, 0x2a, 0x6c, 1, 0x24, 1, 0xc5, 0x6d, 1};
    const unsigned char advance[] = {0x62, 4, 0x24, 2, 0xc6, 0x63, 4};
    append(code, update);
    append(code, advance);
    link(code, first_test, code.size());
    const unsigned char test[] = {0x62, 4, 0x24, 0};
    append(code, test);
    link(code, branch(code, 0x17), head);
    const unsigned char result[] = {0xd0, 0x6c, 1, 0x48};
    append(code, result);
    const Bytes swf = sliced_field_movie(SlicedOneField, true, 0, 2000, &code);
    Outcome reference = Outcome();
    for (size_t mode = 0; mode < sizeof(Modes) / sizeof(*Modes); ++mode)
    {
        SlicedFieldProbe probe = SlicedFieldProbe();
        probe.mutate = true;
        probe.fractional = true;
        const Outcome out = play(swf, Modes[mode], 0, install_sliced_field_probe, &probe);
        if (!mode)
        {
            reference = out;
        }
        const bool fallback = full_sliced_field_doses(probe, 1) && !full_sliced_field_doses(probe, 2);
        if (!probe.changed || out.status != FVM_OK || !general_same_outcome(reference, out) ||
            out.lines != std::vector<std::string>(3, "1110") || (require && mode == 2 && !fallback))
        {
            std::fprintf(stderr, "field rebind mode %d status %d work %lu/%lu regions %lu first %s steps %lu/%lu\n",
                Modes[mode], out.status, out.work, reference.work, out.regions,
                out.lines.empty() ? "" : out.lines.front().c_str(), probe.work.resumed[0], probe.work.resumed[1]);
            return false;
        }
    }
    return true;
}
