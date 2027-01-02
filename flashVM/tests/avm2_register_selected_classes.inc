/* Copyright (c) 2027 bhgv
 * [GC:] EN: Exercise separate guarded call targets reached through copied receiver locals.
 * RU: Проверить разные цели вызова после выбора получателя и копирования локальных слотов.
 */


/* EN: Join two receiver assignments, copy the choice, then execute a getter,
 * a numeric call and a field update using their results in strict ABC order.
 * RU: Объединить присваивания получателя, скопировать выбор и выполнить
 * геттер, числовой вызов и запись поля с их результатами в порядке ABC. */
Bytes selected_class_run()
{
    const unsigned char init[] = {0xd0, 0x30, 0xd2, 0x63, 6};
    Bytes code(init, init + sizeof(init));
    const size_t head = code.size();
    const unsigned char parity[] = {0x62, 6, 0x24, 1, 0xa8};
    append(code, parity);
    const size_t even = branch(code, 0x12);
    const unsigned char first[] = {0xd0, 0xd7};
    append(code, first);
    const size_t join = branch(code, 0x10);
    link(code, even, code.size());
    const unsigned char second[] = {0xd1, 0xd7};
    append(code, second);
    link(code, join, code.size());
    const unsigned char calls[] = {0xd3, 0x63, 4, 0x62, 4, 0x66, 10, 0x2a, 0x66, 9, 0x24, 1, 0xa0,
        0x46, 7, 1, 0x63, 5, 0x62, 4, 0x2a, 0x66, 6, 0x62, 5, 0xa0,
        0x24, 1, 0x24, 2, 0xa3, 0xa0, 0x61, 6, 0xc3, 6, 0x62, 6};
    append(code, calls);
    link(code, branch(code, 0x11), head);
    const unsigned char result[] = {0x62, 4, 0x66, 6, 0x48};
    append(code, result);
    return code;
}


/* EN: The second implementation repeats its write and returns a larger result.
 * RU: Вторая реализация повторяет запись и возвращает увеличенный результат. */
Bytes selected_class_call(bool counted)
{
    const unsigned char scope[] = {0xd0, 0x30};
    Bytes code(scope, scope + sizeof(scope));
    if (counted)
    {
        const unsigned char trips[] = {0x24, 2, 0xd6};
        append(code, trips);
    }
    const size_t head = code.size();
    const unsigned char write[] = {0xd0, 0x2a, 0x66, 6, 0xd1, 0xa0, 0x61, 6};
    append(code, write);
    if (counted)
    {
        const unsigned char step[] = {0xc3, 2, 0xd2};
        append(code, step);
        link(code, branch(code, 0x11), head);
    }
    code.push_back(0xd1);
    if (counted)
    {
        const unsigned char add[] = {0x24, 1, 0xa0};
        append(code, add);
    }
    code.push_back(0x48);
    return code;
}


/* EN: Build either unrelated slot layouts or an explicit subclass override.
 * Base-typed receivers can hide one or two overrides. An allocating getter
 * exercises the ordinary fallback for a target that cannot be inlined.
 * RU: Построить независимые раскладки полей либо явное переопределение.
 * За базовым типом могут скрываться одно или два переопределения. Геттер
 * с выделением памяти проверяет штатный выход для невстраиваемой цели. */
Bytes selected_class_movie(bool inherited, bool hidden, unsigned long visits, bool both = false, bool allocating = false)
{
    const unsigned char pools[] = {16, 0, 46, 0, 0, 0, 0};
    Bytes abc(pools, pools + sizeof(pools));
    const char *names[] = {"Object", "DispatchA", "DispatchB", "trace", "Number", "value", "advance", "run", "amount", "self", "int"};
    u30(abc, sizeof(names) / sizeof(*names) + 1);
    for (size_t i = 0; i < sizeof(names) / sizeof(*names); ++i)
    {
        string(abc, names[i]);
    }
    const unsigned char spaces[] = {2, 0x16, 0, 1, 12};
    append(abc, spaces);
    for (unsigned char i = 1; i < 12; ++i)
    {
        const unsigned char name[] = {7, 1, i};
        append(abc, name);
    }
    const unsigned char signatures[] = {
        12, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
        1, 5, 5, 0, 0, 2, 5, static_cast<unsigned char>(hidden ? 2 : 3), 5, 0, 0, 0, 5, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, 1, 5, 5, 0, 0, 0, 5, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0
    };
    append(abc, signatures);
    const unsigned char traits[] = {
        0, 2, 2, 1, 1, 0, 2, 5, 6, 0, 1, 5, 0, 7, 1, 0, 3, 8, 1, 0, 4, 9, 2, 0, 5, 10, 2, 0, 10,
        3, static_cast<unsigned char>(inherited ? 2 : 1), 1, 0, 7, static_cast<unsigned char>(inherited ? 3 : 4)
    };
    append(abc, traits);
    if (!inherited)
    {
        const unsigned char slot[] = {6, 0, 1, 11, 0};
        append(abc, slot);
    }
    const unsigned char rest[] = {7, static_cast<unsigned char>(inherited ? 0x21 : 1), 0, 8,
        9, static_cast<unsigned char>(inherited ? 0x22 : 2), 0, 9,
        10, static_cast<unsigned char>(inherited ? 0x22 : 2), 0, 11,
        1, 0, 6, 0, 1, 0, 2, 2, 4, 1, 0, 3, 4, 2, 1, 12};
    append(abc, rest);
    const unsigned char create[] = {0xd0, 0x30, 0xd0, 0x60, 1, 0x2a, 0x30, 0x58, 0, 0x1d, 0x68, 2, 0xd0};
    Bytes entry(create, create + sizeof(create));
    if (inherited)
    {
        const unsigned char base_scope[] = {0x60, 1, 0x30};
        append(entry, base_scope);
    }
    const unsigned char define[] = {0x60, static_cast<unsigned char>(inherited ? 2 : 1), 0x2a, 0x30, 0x58, 1, 0x1d};
    append(entry, define);
    if (inherited)
    {
        entry.push_back(0x1d);
    }
    const unsigned char call[] = {0x68, 3, 0x60, static_cast<unsigned char>(both ? 3 : 2), 0x42, 0, 0xd5,
        0x60, 3, 0x42, 0, 0xd6, 0x5d, 4, 0xd1, 0xd2, 0x25};
    append(entry, call);
    u30(entry, visits);
    const unsigned char report[] = {0x46, 8, 2, 0x4f, 4, 1,
        0x5d, 4, 0xd1, 0x66, 6, 0x4f, 4, 1, 0x5d, 4, 0xd2, 0x66, 6, 0x4f, 4, 1, 0x47};
    append(entry, report);
    body(abc, 0, 4, 3, 0, inherited ? 3 : 2, &entry[0], entry.size());
    const unsigned char empty[] = {0x47};
    const unsigned char ctor_a[] = {0xd0, 0x49, 0, 0xd0, 0x24, 10, 0x61, 6, 0x47};
    const unsigned char ctor_b[] = {0xd0, 0x49, 0, 0xd0, 0x24, 20, 0x61, 6, 0x47};
    const Bytes first = selected_class_call(false), second = selected_class_call(true), run = selected_class_run();
    unsigned char getter[] = {0xd0, 0x30, 0xd0, 0x2a, 0x66, 6, 0x24, 1, 0xa0, 0x61, 6, 0x24, 1, 0x48};
    body(abc, 1, 0, 1, 2, 2, empty, sizeof(empty));
    body(abc, 2, 2, 1, 3, 3, ctor_a, sizeof(ctor_a));
    body(abc, 3, 3, 2, 3, 4, &first[0], first.size());
    body(abc, 4, 4, 7, 3, 4, &run[0], run.size());
    body(abc, 5, 3, 1, 3, 4, getter, sizeof(getter));
    const unsigned char outer = inherited ? 4 : 3;
    body(abc, 6, 0, 1, outer - 1, outer - 1, empty, sizeof(empty));
    body(abc, 7, 2, 1, outer, outer, ctor_b, sizeof(ctor_b));
    body(abc, 8, 3, 3, outer, outer + 1, &second[0], second.size());
    getter[7] = getter[12] = 2;
    body(abc, 9, 3, 1, outer, outer + 1, getter, sizeof(getter));
    const unsigned char first_self[] = {0xd0, 0x30, 0xd0, 0x48};
    const unsigned char second_self[] = {0xd0, 0x30, 0xd0, 0x66, 6, 0x11, 2, 0, 0, 0xd0, 0x48, 0xd0, 0x48};
    body(abc, 10, 1, 1, 3, 4, first_self, sizeof(first_self));
    const unsigned char allocation[] = {0xd0, 0x30, 0x56, 0, 0x29, 0xd0, 0x48};
    body(abc, 11, 1, 1, outer, outer + 1, allocating ? allocation : second_self,
        allocating ? sizeof(allocation) : sizeof(second_self));
    return movie(abc, 0, false, 10);
}


/* EN: Find the first of two full passages after any constructor regions.
 * RU: Найти первую из двух полных порций после возможных участков конструктора. */
unsigned long selected_class_checkpoint(const GeneralReturnProbe &probe)
{
    const unsigned long slack = 128; /* More than one loop iteration including its longest call path. */
    unsigned long previous = probe.before;
    bool full = false;
    for (size_t i = 0; i < probe.samples; ++i)
    {
        const unsigned long next = probe.resumed[i];
        const unsigned long dose = next - previous;
        const bool current = dose >= FVM_AVM2_REGISTER_POLL_WORK - slack && dose <= FVM_AVM2_REGISTER_POLL_WORK;
        if (full && current)
        {
            return previous;
        }
        full = current;
        previous = next;
    }
    return 0;
}


/* EN: Verify independent field layouts, an override and exact work at exits.
 * RU: Сверить независимые раскладки полей, переопределение и точный учёт на выходах. */
bool verify_selected_classes(bool require)
{
    for (size_t shape = 0; shape < 5; ++shape)
    {
        const Bytes swf = selected_class_movie(shape != 0, shape >= 2, 1000, shape == 3, shape == 4);
        const Outcome base = play(swf, Modes[0], 0);
        const char *own = shape == 3 ? "6270" : "2760";
        const char *answers[] = {own, own, shape ? "6270" : "6020"};
        if (base.status != FVM_OK || base.lines != std::vector<std::string>(answers, answers + 3))
        {
            std::fprintf(stderr, "selected classes interpreter shape %lu status %d result %s\n",
                static_cast<unsigned long>(shape), base.status, base.lines.empty() ? "" : base.lines.front().c_str());
            return false;
        }
        for (size_t mode = 1; mode < sizeof(Modes) / sizeof(*Modes); ++mode)
        {
            GeneralReturnProbe probe = GeneralReturnProbe();
            const Outcome out = play(swf, Modes[mode], 0, install_general_return_probe, &probe);
            const unsigned long wrappers = shape == 3 ? 8 : shape ? 7 : 6;
            const unsigned long edge = selected_class_checkpoint(probe);
            const bool resumed = edge && out.native == out.regions + wrappers;
            if (!general_same_outcome(base, out) || (require && mode == 2 && resumed != (shape != 4)))
            {
                std::fprintf(stderr, "selected classes shape %lu mode %d work %lu/%lu native %lu regions %lu checkpoint %lu..%lu..%lu\n",
                    static_cast<unsigned long>(shape), Modes[mode], out.work, base.work, out.native, out.regions,
                    probe.before, probe.resumed[0], probe.resumed[1]);
                return false;
            }
            if (resumed)
            {
                for (unsigned long limit = edge - 5; limit < edge + 75; ++limit)
                {
                    if (!general_same_outcome(play(swf, Modes[0], limit), play(swf, Modes[mode], limit)))
                    {
                        std::fprintf(stderr, "selected classes mode %d work limit %lu\n", Modes[mode], limit);
                        return false;
                    }
                }
            }
        }
    }
    return true;
}


/* EN: Measure one SWF with two field representations and different virtual targets.
 * RU: Измерить один SWF с двумя представлениями полей и разными виртуальными целями. */
bool benchmark_selected_classes()
{
    return measure_sliced_calls(selected_class_movie(true, true, 2000, true), "12520");
}


/* EN: Two individually bounded calls exceed one passage together. Observe
 * the first field write at the forward checkpoint and cancel at that edge.
 * RU: Два ограниченных вызова вместе превышают квант. Проверить запись
 * первого вызова в прямой контрольной точке и отменить исполнение там. */
bool verify_call_passage_split(bool require)
{
    const unsigned char init[] = {0xd0, 0x30, 0xd2, 0x63, 4};
    Bytes code(init, init + sizeof(init));
    const size_t head = code.size();
    const unsigned char call[] = {0xd0, 0x24, 1, 0x4f, 6, 1};
    append(code, call);
    const unsigned char parity[] = {0x62, 4, 0x24, 1, 0xa8};
    append(code, parity);
    const size_t skip = branch(code, 0x12);
    code.push_back(0x02);
    link(code, skip, code.size());
    append(code, call);
    const unsigned char step[] = {0xc3, 4, 0x62, 4};
    append(code, step);
    link(code, branch(code, 0x11), head);
    const unsigned char result[] = {0xd0, 0x66, 5, 0x48};
    append(code, result);

    const unsigned char prefix[] = {0xd0, 0x30, 0x25};
    Bytes bump(prefix, prefix + sizeof(prefix));
    u30(bump, 270);
    bump.push_back(0xd6);
    const size_t repeat = bump.size();
    const unsigned char write[] = {0xd0, 0x2a, 0x66, 5, 0xd1, 0xa0, 0x61, 5, 0xc3, 2, 0xd2};
    append(bump, write);
    link(bump, branch(bump, 0x11), repeat);
    bump.push_back(0x47);

    const Bytes swf = sliced_field_movie(SlicedLinearCall, false, 0, 8, &code, false, &bump);
    const Outcome base = play(swf, Modes[0], 0);
    const char *answers[] = {"4330", "4330", "20"};
    if (base.status != FVM_OK || base.lines != std::vector<std::string>(answers, answers + 3))
    {
        return false;
    }
    for (size_t mode = 1; mode < sizeof(Modes) / sizeof(*Modes); ++mode)
    {
        SlicedFieldProbe probe = SlicedFieldProbe();
        const Outcome out = play(swf, Modes[mode], 0, install_sliced_field_probe, &probe);
        const unsigned long edge = probe.work.resumed[0];
        const bool split = out.regions == 16 && edge > probe.work.before &&
            edge - probe.work.before <= FVM_AVM2_REGISTER_POLL_WORK && probe.first == 280 && probe.second == 550;
        if (!general_same_outcome(base, out) || (require && mode == 2 && !split))
        {
            std::fprintf(stderr, "split call passage mode %d work %lu/%lu native %lu regions %lu field %.0f..%.0f\n",
                Modes[mode], out.work, base.work, out.native, out.regions, probe.first, probe.second);
            return false;
        }
        if (split)
        {
            for (unsigned long limit = edge - 5; limit < edge + 25; ++limit)
            {
                if (!general_same_outcome(play(swf, Modes[0], limit), play(swf, Modes[mode], limit)))
                {
                    return false;
                }
            }
            SlicedFieldProbe canceled = SlicedFieldProbe();
            canceled.work.cancel_at = edge;
            const Outcome stopped = play(swf, Modes[mode], 0, install_sliced_field_probe, &canceled);
            if (stopped.status != FVM_ERROR || stopped.work != edge || canceled.last != 280 || !stopped.lines.empty())
            {
                return false;
            }
        }
    }
    return true;
}
