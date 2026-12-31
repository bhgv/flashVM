/* Copyright (c) 2026 bhgv
 * EN: Assemble two compiler-shaped diamonds with distinct Boolean and scalar locals.
 * RU: Собрать два ветвления формы компилятора с разными булевыми и числовыми локальными.
 */


/* EN: Append a condition with a bypass and explicit jumps from both arms.
 * value is the operand local compared to boundary using compare.
 * boolean stores the condition, branch consumes it, and taken and other
 * receive the updated counter. A nonzero companion shares the taken write.
 * RU: Добавить условие с обходом и явными переходами из обеих ветвей.
 * compare сравнивает локальную value с boundary. Условие записывается в boolean,
 * branch читает его, а taken и other получают новое значение счётчика.
 * Ненулевой companion разделяет запись с taken. */
void append_diamond(Bytes &code, unsigned char value, unsigned char boundary, unsigned char compare,
                    unsigned char boolean, unsigned char branch, unsigned char taken, unsigned char other,
                    unsigned char companion = 0)
{
    const unsigned char diamond[] = {
        0x62, value, 0x24, boundary, compare, 0x63, boolean, 0x62, boolean, branch, 4, 0, 0,
        0x10, static_cast<unsigned char>(companion ? 13 : 10), 0, 0,
        0xc2, 1, 0xd1, 0x63, taken
    };
    append(code, diamond);
    if (companion)
    {
        const unsigned char write[] = {0xd1, 0x63, companion};
        append(code, write);
    }
    const unsigned char tail[] = {
        0x02, 0x10, 10, 0, 0,
        0xc3, 1, 0xd1, 0x63, other, 0x02, 0x10, 0, 0, 0
    };
    append(code, tail);
}


/* EN: Append the branch chain selected by scenario to code. Exercise an
 * undefined input, an external join entry, overlapping writes and reuse
 * of the predicate's frame slot. A skipped write must preserve a string.
 * RU: Добавить в code цепочку для scenario. Проверить неопределённый вход,
 * внешний переход к слиянию, повторные записи и повторное использование
 * слота условия. При пропуске записи строка должна сохраниться. */
void explicit_chain(Bytes &code, Scenario scenario)
{
    Bytes first;
    append_diamond(first, 1, 10, 0xaf, 2, 0x11, 3, 4);
    if (scenario == RoutedChainConflictNeither)
    {
        const unsigned char old[] = {0x2c, 6, 0xd7}; /* Preserve the original "start" in local 3. */
        append(code, old);
    }
    if (scenario == RoutedChainExternal)
    {
        const unsigned char entry[] = {0xd1, 0x24, 99, 0x17, static_cast<unsigned char>(first.size()), 0, 0};
        append(code, entry);
    }
    code.insert(code.end(), first.begin(), first.end());
    const unsigned char prefix[] = {
        0x62, static_cast<unsigned char>(scenario == RoutedChainCross ? 3 : 1), 0x63, 8
    };
    append(code, prefix);
    const unsigned char boundary = scenario == RoutedChainConflictBoth ? 12 : scenario == RoutedChainConflictNeither ? 8 : 11;
    const unsigned char boolean = scenario == RoutedChainReused ? 2 : 5;
    const unsigned char other = scenario >= RoutedChainConflict ? 3 : 7;
    append_diamond(code, 8, boundary, 0xae, boolean, 0x12, 6, other);
    const unsigned char result[] = {
        0xd3, 0x2c, 7, 0xa0, 0x62, 4, 0xa0, 0x2c, 7, 0xa0, 0x62, 6, 0xa0,
        0x2c, 7, 0xa0, 0x62, 7, 0xa0, 0x2c, 7, 0xa0, 0xd2, 0xa0, 0x2c, 7, 0xa0, 0x62, 5, 0xa0, 0x48
    };
    append(code, result);
}
