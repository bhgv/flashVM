/* Copyright (c) 2027 bhgv
 * EN: Differential tests for x64 comparison leaves and local property reads.
 * RU: Сравнение машинных проверок x64 и чтения свойств с интерпретатором.
 */


/* EN: Emit a Counter class with an observable getter. The receiver and the
 * first destination alias. Return a movie whose getter traces 77 and returns 42.
 * RU: Создать класс Counter с наблюдаемым геттером. Получатель совпадает с
 * первым назначением. В фильме геттер выводит 77 и возвращает 42. */
Bytes getter_movie(bool branch = false)
{
    const unsigned char version[] = {16, 0, 46, 0, 0, 0, 0, 6};
    Bytes abc(version, version + sizeof(version));
    string(abc, "Object");
    string(abc, "Counter");
    string(abc, "value");
    string(abc, "read");
    string(abc, "trace");
    const unsigned char pools[] = {
        2, 0x16, 0, 0, 6, 7, 1, 1, 7, 1, 2, 7, 1, 3, 7, 1, 4, 7, 1, 5,
        4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
        0, 1, 2, 1, 1, 0, 2, 0, 1, 1, 4, 2, 0, 3,
        1, 0, 1, 2, 4, 1, 0, 4
    };
    append(abc, pools);
    const unsigned char script[] = {
        0xd0, 0x30, 0xd0, 0x60, 1, 0x2a, 0x30, 0x58, 0, 0x1d, 0x2a, 0xd5, 0x68, 2,
        0xd1, 0x66, 4, 0xd5, 0xd1, 0xd6, 0x5d, 5, 0xd2, 0x4f, 5, 1, 0x47
    };
    const unsigned char cinit[] = {0x47};
    const unsigned char iinit[] = {0xd0, 0x49, 0, 0x47};
    const unsigned char getter[] = {0x5d, 5, 0x24, 77, 0x4f, 5, 1, 0x24, 42, 0x48};
    Bytes code(script, script + sizeof(script));
    if (branch)
    {
        /* EN: Copy the inverted result and branch without replaying the getter.
         * RU: Скопировать инверсию и перейти без повторного вызова геттера. */
        code.resize(sizeof(script) - 8);
        const unsigned char test[] = {0x96, 0xd6, 0xd2};
        append(code, test);
        const size_t skip = jump(code, 0x11);
        const unsigned char output[] = {0x5d, 5, 0xd1, 0x4f, 5, 1};
        append(code, output);
        patch(code, skip, code.size());
        code.push_back(0x47);
    }
    body(abc, 0, 3, 3, 0, 2, &code[0], code.size());
    body(abc, 1, 1, 1, 2, 2, cinit, sizeof(cinit));
    body(abc, 2, 1, 1, 3, 3, iinit, sizeof(iinit));
    body(abc, 3, 2, 1, 2, 2, getter, sizeof(getter));
    return movie(abc, 0);
}


/* EN: Return a loop with a visible comparison, branch and temporary locals.
 * Use null for op zero and a dynamic array read for op one. Other opcodes
 * compare a forwarded number with rhs or NaN. Repeat count times.
 * RU: Вернуть цикл на count проходов с наблюдаемыми флагами и слотами.
 * Ноль задаёт null, единица чтение массива, остальные op задают сравнение
 * вычисленного числа с rhs либо NaN. */
Bytes comparison_movie(unsigned long count, unsigned char op, bool unordered, unsigned char rhs = 11)
{
    const bool index_equal = op >= 6 && op <= 10;
    const unsigned char version[] = {16, 0, 46, 0, 0, 0, 2};
    Bytes abc(version, version + sizeof(version));
    number(abc, std::numeric_limits<double>::quiet_NaN());
    const unsigned char tables[] = {
        4, 5, 't', 'r', 'a', 'c', 'e', 5, 's', 't', 'a', 'r', 't', 2, '4', '2',
        2, 0x16, 0, 2, 1, 1, 3, 7, 1, 1, 0x1b, 1,
        1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 1
    };
    append(abc, tables);
    const unsigned char init[] = {0xd0, 0x30, 0x25};
    Bytes code(init, init + sizeof(init));
    u30(code, count);
    const unsigned char setup[] = {0xd5, 0x21, 0xd6, 0x24, 0, 0xd7};
    append(code, setup);
    if (op == 1 || index_equal)
    {
        const unsigned char array[] = {0x24, 42, 0x56, 1, 0xd6};
        append(code, array);
    }
    const unsigned char start[] = {0x5d, 1, 0x2c, 2, 0x4f, 1, 1};
    append(code, start);
    const size_t head = code.size();
    if (!op)
    {
        const unsigned char empty[] = {0x20, 0xd7, 0xd3, 0xd2, 0xab};
        append(code, empty);
    }
    else if (op == 1)
    {
        const unsigned char get[] = {0xd2, 0xd3, 0x66, 2, 0x63, 4, 0x62, 4, 0x63, 5, 0x62, 5};
        append(code, get);
    }
    else if (index_equal)
    {
        /* EN: Exercise an own element, a hole, coercion and an ordinary
         * named property. The temporary alias follows the indexed store.
         * RU: Проверить элемент, пропуск, преобразование и именное
         * свойство. Копия второго операнда следует за записью элемента. */
        if (op == 7 || op == 9)
        {
            const unsigned char key[] = {0x24, static_cast<unsigned char>(op == 7 ? 1 : 0xff), 0xd7};
            append(code, key);
        }
        if (op == 9)
        {
            const unsigned char named[] = {0xd2, 0xd3, 0x24, 42, 0x61, 2};
            append(code, named);
        }
        if (op == 7)
        {
            const unsigned char null_right[] = {0x20, 0x63, 6};
            append(code, null_right);
        }
        else
        {
            const unsigned char right[] = {static_cast<unsigned char>(op == 8 ? 0x2c : 0x24),
                static_cast<unsigned char>(op == 8 ? 3 : op == 10 ? 41 : 42), 0x63, 6};
            append(code, right);
        }
        const unsigned char compare[] = {0xd2, 0xd3, 0x66, 2, 0x63, 4, 0x62, 6, 0x63, 5,
            0x62, 4, 0x62, 5, static_cast<unsigned char>(op == 6 || op == 10 ? 0xac : 0xab), 0x63, 7, 0x62, 7};
        append(code, compare);
    }
    else if (op == 3 || op == 4 || op == 5)
    {
        /* EN: Reuse a destination across stores. A string forces numeric fallback.
         * RU: Повторно использовать назначение. Строка требует общего пути. */
        unsigned char math[] = {0x24, 3, 0xd6, 0xd2, 0x24, 2, 0xa2, 0xd6, 0xd2, 0x91,
            0x63, 4, 0x62, 4, 0x93, 0x63, 5, 0x62, 5, 0x24, 2, 0xa3, 0xd7, 0xd3,
            0x90, 0x63, 6, 0x62, 6};
        if (op == 4)
        {
            math[0] = 0x2c;
            math[1] = 2;
        }
        if (op == 5)
        {
            /* EN: Force a non-numeric store between arithmetic regions.
             * RU: Разделить арифметические участки записью строки. */
            const unsigned char marker[] = {0x2c, 2, 0x63, 7};
            append(code, marker);
        }
        append(code, math);
    }
    else
    {
        const unsigned char compute[] = {0x24, 3, 0xd6, 0xd2, 0x24, 2, 0xa2, 0xd6,
            0xd2, 0x24, 5, 0xa0, 0xd7, 0xd3};
        append(code, compute);
        code.push_back(unordered ? 0x2f : 0x24);
        code.push_back(unordered ? 1 : rhs);
        if (op >= 0xab)
        {
            code.push_back(op);
        }
    }
    if (!op || op >= 0xab)
    {
        const unsigned char consume[] = {0x63, 4, 0x62, 4, 0x96, 0x63, 5, 0x62, 5, 0x63, 6, 0x62, 5};
        append(code, consume);
    }
    const size_t taken = jump(code, op >= 0x0c && op < 0xab ? op : 0x11);
    const unsigned char left[] = {0x24, 11, 0x63, 7};
    append(code, left);
    const size_t join = jump(code, 0x10);
    patch(code, taken, code.size());
    const unsigned char right[] = {0x24, 23, 0x63, 7};
    append(code, right);
    patch(code, join, code.size());
    const unsigned char decrement[] = {0xc3, 1, 0xd1};
    append(code, decrement);
    patch(code, jump(code, 0x11), head);
    const unsigned char output[] = {0x5d, 1, 0x62, 7, 0x4f, 1, 1, 0x5d, 1, 0xd3, 0x4f, 1, 1,
        0x5d, 1, 0x62, 4, 0x4f, 1, 1, 0x5d, 1, 0x62, 5, 0x4f, 1, 1, 0x5d, 1, 0x62, 6, 0x4f, 1, 1, 0x47};
    append(code, output);
    body(abc, 0, 3, 8, 0, 1, &code[0], code.size());
    return movie(abc, 0);
}


/* EN: Compare each engine with the interpreter. Check every possible cutoff
 * for representative paths, including a getter with side effects.
 * RU: Сверить режимы с интерпретатором. На характерных путях проверить
 * каждую границу бюджета, включая геттер с побочными эффектами. */
bool compare_cutoffs(const Bytes &swf, unsigned int id, bool cutoffs, bool require)
{
    Result full = Result();
    if (play(swf, Modes[0], 0, full) != FVM_OK || full.lines.size() != (id == 2 ? 2U : 5U) ||
        (id == 2 && (full.lines[0] != "77" || full.lines[1] != "42")) ||
        (id >= 6 && id <= 10 && full.lines[0] != (id == 10 ? "11" : "23")))
    {
        std::fprintf(stderr, "AVM2 comparison fixture failed at %u, lines=%lu\n", id, (unsigned long)full.lines.size());
        return false;
    }
    const unsigned long last = cutoffs ? full.total_work : 0;
    for (unsigned long limit = 0; limit <= last; ++limit)
    {
        Result expected = Result();
        const FVM_Result status = play(swf, Modes[0], limit, expected);
        for (size_t mode = 1; mode < 3; ++mode)
        {
            Result actual = Result();
            if (play(swf, Modes[mode], limit, actual) != status || actual.total_work != expected.total_work ||
                actual.lines != expected.lines || (require && mode == 2 && !limit && !actual.regions))
            {
                std::fprintf(stderr, "AVM2 comparison %u mode=%lu limit=%lu regions=%lu\n",
                    id, (unsigned long)mode, limit, actual.regions);
                return false;
            }
        }
    }
    return true;
}


/* EN: Cover ordered and unordered outcomes for every supported comparison.
 * RU: Проверить упорядоченные и неупорядоченные операнды для всех сравнений. */
bool verify_comparisons(bool require)
{
    const unsigned char ops[] = {0, 1, 0xab, 0xac, 0xad, 0xae, 0xaf, 0xb0, 0x0c, 0x0d, 0x0e, 0x0f,
                                 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1a};
    for (size_t i = 0; i < sizeof(ops); ++i)
    {
        const unsigned char op = ops[i];
        if (!compare_cutoffs(comparison_movie(1, op, false), op, i < 3 || op == 0x0c, require && op != 1) ||
            (op > 1 && (!compare_cutoffs(comparison_movie(1, op, true), op, false, require) ||
                        !compare_cutoffs(comparison_movie(1, op, false, 10), op, false, require) ||
                        !compare_cutoffs(comparison_movie(1, op, false, 12), op, false, require))))
        {
            return false;
        }
    }
    return compare_cutoffs(getter_movie(), 2, true, false) &&
        compare_cutoffs(getter_movie(true), 2, true, false) &&
        compare_cutoffs(comparison_movie(1, 3, false), 3, true, require) &&
        compare_cutoffs(comparison_movie(1, 4, false), 4, true, false) &&
        compare_cutoffs(comparison_movie(1, 5, false), 5, true, require) &&
        compare_cutoffs(comparison_movie(1, 6, false), 6, true, false) &&
        compare_cutoffs(comparison_movie(1, 7, false), 7, true, false) &&
        compare_cutoffs(comparison_movie(1, 8, false), 8, true, false) &&
        compare_cutoffs(comparison_movie(1, 9, false), 9, true, false) &&
        compare_cutoffs(comparison_movie(1, 10, false), 10, true, false);
}


/* EN: Measure six 1001-iteration programs. Rotate the first engine and
 * check the output and work against the first interpreted execution.
 * RU: Измерить шесть программ по 1001 итерации. Чередовать первый режим,
 * сверяя вывод и расход команд с первым исполнением интерпретатора. */
bool benchmark_comparisons()
{
    const unsigned char ops[] = {0, 1, 0xae, 0x0c, 3, 5};
    const char *names[] = {"null", "indexed", "ordered", "unordered", "assignments", "mixed_stores"};
    for (size_t i = 0; i < sizeof(ops); ++i)
    {
        const Bytes swf = comparison_movie(1001, ops[i], i == 3);
        Result expected = Result();
        if (play(swf, Modes[0], 0, expected) != FVM_OK || expected.lines.size() != 5)
        {
            return false;
        }
        std::vector<double> samples[3];
        for (unsigned round = 0; round < 505; ++round)
        {
            for (unsigned offset = 0; offset < 3; ++offset)
            {
                const unsigned mode = (round + offset) % 3;
                Result result = Result();
                if (play(swf, Modes[mode], 0, result) != FVM_OK || result.lines != expected.lines ||
                    result.total_work != expected.total_work || result.milliseconds.size() != 1)
                {
                    std::fprintf(stderr, "AVM2 comparison benchmark failed for %s mode %u\n", names[i], mode);
                    return false;
                }
                if (round >= 4)
                {
                    samples[mode].push_back(result.milliseconds[0]);
                }
            }
        }
        for (unsigned mode = 0; mode < 3; ++mode)
        {
            std::sort(samples[mode].begin(), samples[mode].end());
        }
        std::printf("comparison=%s n=501 median_ms interpreter=%.5f legacy=%.5f register=%.5f work=%lu\n",
            names[i], samples[0][250], samples[1][250], samples[2][250], expected.total_work);
    }
    return true;
}
