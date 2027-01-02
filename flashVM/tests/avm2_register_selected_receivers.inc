/* Copyright (c) 2027 bhgv
 * [GC:] EN: Exercise selected receivers flowing through ABC local assignments.
 * RU: Проверить выбор получателя через присваивания локальных слотов ABC.
 */


/* EN: Choose a receiver in a diamond, then use a single merged call site.
 * With an ordinary suffix, its field read must see the published reference.
 * Otherwise also use the previous iteration's receiver before changing it.
 * RU: Выбирать получателя в двух ветвях и выполнять один вызов после слияния.
 * Штатный хвост читает поле по опубликованной ссылке. Без хвоста проверяется
 * также получатель предыдущего прохода до его смены. */
Bytes selected_receiver_body(bool ordinary, bool skip_first_copy, bool getter = false)
{
    const unsigned char init[] = {0xd0, 0x30, 0xd2, 0x63, 4};
    Bytes code(init, init + sizeof(init));
    if (!ordinary && !skip_first_copy)
    {
        const unsigned char input[] = {0xd1, 0x63, 5};
        append(code, input);
    }
    const size_t head = code.size();
    if (!ordinary)
    {
        const unsigned char previous[] = {0x62, 5, 0x2a, 0x66, 5, 0x24, 1, 0xa0, 0x61, 5};
        append(code, previous);
    }
    const unsigned char parity[] = {0x62, 4, 0x24, 1, 0xa8};
    append(code, parity);
    const size_t even = branch(code, 0x12);
    code.push_back(0xd0);
    const unsigned char coerce[] = {0x80, 2};
    const unsigned char copy[] = {0x63, 5};
    if (getter)
    {
        append(code, coerce);
    }
    append(code, copy);
    const size_t join = branch(code, 0x10);
    link(code, even, code.size());
    code.push_back(0xd1);
    if (getter)
    {
        append(code, coerce);
    }
    append(code, copy);
    link(code, join, code.size());
    const unsigned char receiver[] = {0x62, 5};
    append(code, receiver);
    if (getter)
    {
        const unsigned char amount[] = {0x2a, 0x66, 9, 0x24, 1, 0xa0};
        append(code, amount);
    }
    else
    {
        code.push_back(0xd3);
    }
    const unsigned char body_code[] = {0x4f, 6, 1, 0xc3, 4, 0x62, 4, 0x24, 0};
    append(code, body_code);
    link(code, branch(code, 0x17), head);
    if (ordinary)
    {
        const unsigned char allocation[] = {0x56, 0, 0x29};
        append(code, allocation);
    }
    const unsigned char result[] = {0x62, 5, 0x66, 5, 0x48};
    append(code, result);
    return code;
}


/* EN: Build a getter that changes the field before returning its addend.
 * RU: Построить геттер, меняющий поле перед возвратом слагаемого. */
Bytes selected_amount_getter()
{
    const unsigned char code[] = {0xd0, 0x30, 0xd0, 0x2a, 0x66, 5, 0x24, 1, 0xa0, 0x61, 5, 0x24, 1, 0x48};
    return Bytes(code, code + sizeof(code));
}


/* EN: Compare the returned field and both owners through several machine
 * checkpoints and at budget cutoffs through the selection and counted call.
 * RU: Сверить возвращённое поле и обоих владельцев на нескольких машинных
 * контрольных точках и при исчерпании бюджета во время выбора и вызова. */
bool verify_selected_receiver_loop(bool alias, bool ordinary, bool getter, bool require)
{
    const Bytes run = selected_receiver_body(ordinary, false, getter);
    const Bytes bump = sliced_counted_callee(!getter);
    const Bytes amount = selected_amount_getter();
    const Bytes swf = sliced_field_movie(SlicedLinearCall, alias, 2, 1000, &run, false, &bump, 6, getter ? &amount : 0);
    const char *selected = getter ? (alias ? "8010" : "4009") :
        (alias ? (ordinary ? "4010" : "5010") : (ordinary ? "2010" : "2509"));
    const char *other = alias ? selected : getter ? "4021" : (ordinary ? "2020" : "2521");
    const char *answers[] = {selected, selected, other};
    const std::vector<std::string> expected(answers, answers + 3);
    const Outcome base = play(swf, Modes[0], 0);
    if (base.status != FVM_OK || base.lines != expected)
    {
        std::fprintf(stderr, "selected receiver interpreter alias %d ordinary %d status %d value %s\n",
            alias, ordinary, base.status, base.lines.empty() ? "" : base.lines.front().c_str());
        return false;
    }
    for (size_t mode = 1; mode < sizeof(Modes) / sizeof(*Modes); ++mode)
    {
        SlicedFieldProbe probe = SlicedFieldProbe();
        probe.loop_gate = ordinary;
        probe.collect = getter && require && mode == 2;
        const Outcome out = play(swf, Modes[mode], 0, install_sliced_field_probe, &probe);
        const bool resumed = full_sliced_field_doses(probe, 2) && probe.second > probe.first &&
            (ordinary || out.native == out.regions + (alias ? 4 : 5));
        if (!general_same_outcome(base, out) || (require && mode == 2 && !resumed) ||
            (probe.collect && !probe.collected))
        {
            std::fprintf(stderr, "selected receiver alias %d ordinary %d mode %d work %lu/%lu native %lu regions %lu samples %lu fields %.0f..%.0f\n",
                alias, ordinary, Modes[mode], out.work, base.work, out.native, out.regions,
                static_cast<unsigned long>(probe.work.samples), probe.first, probe.second);
            return false;
        }
        const unsigned long edge = probe.work.resumed[0];
        for (unsigned long delta = 0; edge && delta < 48; ++delta)
        {
            const unsigned long limit = edge - 4 + delta;
            if (!general_same_outcome(play(swf, Modes[0], limit), play(swf, Modes[mode], limit)))
            {
                std::fprintf(stderr, "selected receiver mode %d budget %lu\n", Modes[mode], limit);
                return false;
            }
        }
    }
    return true;
}


/* EN: Keep the prefix effects on a null receiver failure, and preserve the
 * undefined-local error when entry reaches a read before a receiver copy.
 * RU: Сохранить эффекты до вызова с null и ошибку неопределённого слота,
 * если при входе чтение предшествует копированию получателя. */
bool verify_selected_receiver_guards()
{
    const Bytes bump = sliced_counted_callee(false);
    const Bytes nullable = selected_receiver_body(true, false);
    const Bytes undefined = selected_receiver_body(false, true);
    const Bytes movies[] = {
        sliced_field_movie(SlicedNullCall, false, 2, 3, &nullable, false, &bump, 6),
        sliced_field_movie(SlicedLinearCall, false, 2, 3, &undefined, false, &bump, 6)
    };
    for (size_t test = 0; test < sizeof(movies) / sizeof(*movies); ++test)
    {
        const Outcome base = play(movies[test], Modes[0], 0);
        if (!test ? (base.status != FVM_OK || base.lines != std::vector<std::string>(1, "16")) :
            (base.status != FVM_EXCEPTION || base.lines.size() != 0))
        {
            return false;
        }
        for (size_t mode = 1; mode < sizeof(Modes) / sizeof(*Modes); ++mode)
        {
            const Outcome out = play(movies[test], Modes[mode], 0);
            if (!general_same_outcome(base, out))
            {
                std::fprintf(stderr, "selected receiver guard %lu mode %d work %lu/%lu status %d/%d\n",
                    static_cast<unsigned long>(test), Modes[mode], out.work, base.work, out.status, base.status);
                return false;
            }
        }
    }
    return true;
}


/* [GC:] EN: An indexed miss after a selected call must publish the receiver
 * and its field update before replaying the index expression in ABC.
 * RU: При отказе индекса после вызова опубликовать выбранного получателя
 * и запись его поля до повторного выполнения выражения индекса в ABC. */
bool verify_selected_receiver_index_exit(bool require)
{
    const unsigned char init[] = {0xd0, 0x30, 0x24, 2, 0x63, 4};
    Bytes code(init, init + sizeof(init));
    const size_t head = code.size();
    const unsigned char parity[] = {0x62, 4, 0x24, 1, 0xa8};
    append(code, parity);
    const size_t even = branch(code, 0x12);
    const unsigned char own[] = {0xd0, 0x63, 5};
    append(code, own);
    const size_t join = branch(code, 0x10);
    link(code, even, code.size());
    const unsigned char other[] = {0xd1, 0x63, 5};
    append(code, other);
    link(code, join, code.size());
    const unsigned char call[] = {0x62, 5, 0x24, 2, 0x4f, 6, 1};
    append(code, call);
    const unsigned char indexed[] = {0xd2, 0xd3, 0x24, 0, 0xc5, 0x66, 10, 0x73, 0x63, 6};
    append(code, indexed);
    const unsigned char update[] = {0x62, 5, 0x2a, 0x66, 5, 0x62, 6, 0xa0, 0x61, 5, 0xc3, 4, 0x62, 4};
    append(code, update);
    link(code, branch(code, 0x11), head);
    const unsigned char result[] = {0x62, 5, 0x66, 5, 0x48};
    append(code, result);
    const Bytes bump = sliced_counted_callee(false);
    for (unsigned int key = 0; key < 2; ++key)
    {
        const Bytes swf = sliced_field_movie(SlicedLinearCall, false, key, 0, &code, true, &bump, 7);
        const Outcome base = play(swf, Modes[0], 0);
        const char *answers[] = {key ? "16" : "21", key ? "16" : "21", key ? "26" : "31"};
        if (base.status != FVM_OK || base.lines != std::vector<std::string>(answers, answers + 3))
        {
            return false;
        }
        for (size_t mode = 1; mode < sizeof(Modes) / sizeof(*Modes); ++mode)
        {
            const Outcome out = play(swf, Modes[mode], 0);
            if (!general_same_outcome(base, out) || (require && mode == 2 && !out.regions))
            {
                std::fprintf(stderr, "selected receiver index %u mode %d work %lu/%lu native %lu regions %lu\n",
                    key, Modes[mode], out.work, base.work, out.native, out.regions);
                return false;
            }
        }
    }
    return true;
}


/* EN: Require actual sliced execution on whole methods and ordinary loop gates.
 * RU: Потребовать машинные порции в целых методах и на отдельных входах цикла. */
bool verify_selected_receivers(bool require)
{
    return verify_selected_receiver_loop(false, false, false, require) &&
        verify_selected_receiver_loop(true, false, false, require) &&
        verify_selected_receiver_loop(false, true, false, require) &&
        verify_selected_receiver_loop(true, true, false, require) &&
        verify_selected_receiver_loop(false, false, true, require) &&
        verify_selected_receiver_loop(true, false, true, require) && verify_selected_receiver_guards() &&
        verify_selected_receiver_index_exit(require);
}


/* EN: Benchmark the joined receiver, getter, arithmetic and counted call.
 * RU: Измерить путь с объединённым получателем, геттером, арифметикой и счётным вызовом. */
bool benchmark_selected_receivers()
{
    const Bytes run = selected_receiver_body(false, false, true);
    const Bytes bump = sliced_counted_callee(false);
    const Bytes getter = selected_amount_getter();
    return measure_sliced_calls(sliced_field_movie(SlicedLinearCall, false, 2, 2000, &run, false, &bump, 6, &getter), "8009");
}
