/* Copyright (c) 2027 bhgv
 * EN: Check stack-free AVM2 predicates against ordinary handlers, including
 * both branch edges, aliased destinations and a late conversion fallback.
 * RU: Сравнить предикаты без стека со штатными обработчиками AVM2 на обеих
 * ветвях, при совпадении слотов и отказе позднего преобразования.
 */


/* EN: Emit an ABC loop with explicit compiler temporaries. Return its SWF
 * image for count iterations. Select loose null equivalence, strict comparison
 * or a string/number pair that requires the ordinary conversion path.
 * RU: Вернуть SWF с циклом ABC на count итераций и явными временными слотами.
 * Выбирать равенство с null, строгое сравнение либо строку с числом, для
 * которых нужно штатное преобразование. */
Bytes predicate_image(unsigned long count, bool strict, bool dynamic)
{
    const unsigned char header[] = {
        16, 0, 46, 0, 1, 1, 1, 4, 5, 't', 'r', 'a', 'c', 'e', 5, 's', 't', 'a', 'r', 't', 1, '1',
        2, 0x16, 0, 1, 2, 7, 1, 1, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 1
    };
    Bytes abc(header, header + sizeof(header));
    const unsigned char init[] = {0xd0, 0x30, 0x25};
    Bytes code(init, init + sizeof(init));
    u30(code, count);
    code.push_back(0xd5);
    const unsigned char mixed[] = {0x2c, 3, 0xd6, 0x24, 1, 0xd7};
    const unsigned char empty[] = {0x20, 0xd6, 0x21, 0xd7};
    if (dynamic)
    {
        append(code, mixed);
    }
    else
    {
        append(code, empty);
    }
    const unsigned char start[] = {0x26, 0x63, 4, 0x27, 0x63, 5, 0x5d, 1, 0x2c, 2, 0x4f, 1, 1};
    append(code, start);
    const size_t head = code.size();
    const unsigned char decision[] = {0xd2, 0xd3, static_cast<unsigned char>(strict ? 0xac : 0xab), 0x63, 4,
        0x62, 4, 0x96, 0x63, 5, 0x62, 5, 0x63, 6, 0x62, 5};
    append(code, decision);
    const size_t taken = jump(code, 0x11);
    const unsigned char left[] = {0x24, 11, 0x63, 7};
    append(code, left);
    const size_t join = jump(code, 0x10);
    patch(code, taken, code.size());
    const unsigned char right[] = {0x24, 23, 0x63, 7};
    append(code, right);
    patch(code, join, code.size());
    const unsigned char convert[] = {0x62, 6, 0x76, 0x63, 6, 0x62, 6};
    append(code, convert);
    const size_t skipped = jump(code, 0x12);
    const unsigned char increment[] = {0xc2, 7};
    append(code, increment);
    patch(code, skipped, code.size());
    const unsigned char decrement[] = {0xc3, 1, 0xd1};
    append(code, decrement);
    patch(code, jump(code, 0x11), head);
    const unsigned char output[] = {0x5d, 1, 0x62, 7, 0x4f, 1, 1, 0x5d, 1, 0x62, 4, 0x4f, 1, 1,
        0x5d, 1, 0x62, 5, 0x4f, 1, 1, 0x5d, 1, 0x62, 6, 0x4f, 1, 1, 0x47};
    append(code, output);
    body(abc, 0, 2, 8, 0, 1, &code[0], code.size());
    return movie(abc, 0);
}


/* EN: For each predicate compare all four observable results and the exact
 * action count, including a partial budget inside every opcode of one pass.
 * RU: Для каждого предиката сверить четыре наблюдаемых результата и точный
 * расход команд, включая остановку на каждой команде одного прохода. */
bool verify_predicates()
{
    for (unsigned variant = 0; variant < 3; ++variant)
    {
        const bool strict = variant == 1;
        const Bytes swf = predicate_image(1, strict, variant == 2);
        Result expected = Result();
        if (play(swf, Modes[0], 0, expected) != FVM_OK || expected.lines.size() != 4 ||
            expected.lines[0] != (strict ? "24" : "11") || expected.lines[1] != (strict ? "false" : "true") ||
            expected.lines[2] != expected.lines[3] || expected.lines[2] == expected.lines[1])
        {
            std::fprintf(stderr, "AVM2 predicate baseline failed for variant %u\n", variant);
            return false;
        }
        for (unsigned long limit = 0; limit <= expected.total_work; ++limit)
        {
            Result reference = Result();
            const FVM_Result status = play(swf, Modes[0], limit, reference);
            for (size_t m = 1; m < sizeof(Modes) / sizeof(*Modes); ++m)
            {
                Result actual = Result();
                if (play(swf, Modes[m], limit, actual) != status || actual.total_work != reference.total_work ||
                    actual.lines != reference.lines)
                {
                    std::fprintf(stderr, "AVM2 predicate %u mode %d limit %lu\n", variant, Modes[m], limit);
                    return false;
                }
            }
        }
    }
    return true;
}


/* EN: Rotate the starting engine, check identical output and action count,
 * and report 501 cold-context samples per engine after four warmups.
 * RU: Чередовать первый режим, сверять вывод и расход команд и вывести
 * медианы 501 запуска в новых контекстах после четырёх прогревочных серий. */
bool benchmark_predicates()
{
    const char *names[] = {"loose", "strict", "dynamic"};
    for (unsigned variant = 0; variant < 3; ++variant)
    {
        const Bytes swf = predicate_image(1001, variant == 1, variant == 2);
        std::vector<double> samples[3];
        std::vector<std::string> lines;
        for (unsigned round = 0; round < 505; ++round)
        {
            for (unsigned offset = 0; offset < 3; ++offset)
            {
                const unsigned mode = (round + offset) % 3;
                Result result = Result();
                if (play(swf, Modes[mode], 0, result) != FVM_OK || result.lines.size() != 4 ||
                    result.lines[0] != (variant == 1 ? "24" : "11") || result.milliseconds.size() != 1 ||
                    result.total_work != 22056 || (!lines.empty() && result.lines != lines))
                {
                    return false;
                }
                lines = result.lines;
                if (round >= 4)
                {
                    samples[mode].push_back(result.milliseconds[0]);
                }
            }
        }
        for (unsigned i = 0; i < 3; ++i)
        {
            std::sort(samples[i].begin(), samples[i].end());
        }
        std::printf("predicate=%s n=501 median_ms interpreter=%.4f legacy=%.4f register=%.4f\n",
            names[variant], samples[0][250], samples[1][250], samples[2][250]);
    }
    return true;
}
