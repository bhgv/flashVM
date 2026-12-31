/* Copyright (c) 2026 bhgv
 * EN: Assemble two compiler-shaped diamonds with distinct Boolean and scalar locals.
 * RU: Собрать два ветвления формы компилятора с разными булевыми и числовыми локальными.
 */


/* EN: Append a condition with a bypass and explicit jumps from both arms.
 * value is the operand local compared to boundary using compare.
 * boolean stores the condition, branch consumes it, and taken and other receive the updated counter.
 * RU: Добавить условие с обходом и явными переходами из обеих ветвей.
 * compare сравнивает локальную value с boundary. Условие записывается в boolean,
 * branch читает его, а taken и other получают новое значение счётчика. */
void append_diamond(Bytes &code, unsigned char value, unsigned char boundary, unsigned char compare,
                    unsigned char boolean, unsigned char branch, unsigned char taken, unsigned char other)
{
    const unsigned char diamond[] = {
        0x62, value, 0x24, boundary, compare, 0x63, boolean, 0x62, boolean, branch, 4, 0, 0,
        0x10, 10, 0, 0,
        0xc2, 1, 0xd1, 0x63, taken, 0x02, 0x10, 10, 0, 0,
        0xc3, 1, 0xd1, 0x63, other, 0x02, 0x10, 0, 0, 0
    };
    append(code, diamond);
}


/* EN: Carry the updated counter to the next comparison, which stores the
 * opposite Boolean. CrossRead observes an undefined input along one path.
 * ExternalEntry also admits control at the join from outside the first diamond.
 * RU: Передать обновлённый счётчик следующему сравнению с обратным Boolean.
 * CrossRead читает исходный undefined на одном пути. ExternalEntry
 * добавляет вход в слияние извне первого ветвления. */
void explicit_chain(Bytes &code, Scenario scenario)
{
    Bytes first;
    append_diamond(first, 1, 10, 0xaf, 2, 0x11, 3, 4);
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
    append_diamond(code, 8, 11, 0xae, 5, 0x12, 6, scenario == RoutedChainConflict ? 3 : 7);
    const unsigned char result[] = {
        0xd3, 0x2c, 7, 0xa0, 0x62, 4, 0xa0, 0x2c, 7, 0xa0, 0x62, 6, 0xa0,
        0x2c, 7, 0xa0, 0x62, 7, 0xa0, 0x2c, 7, 0xa0, 0xd2, 0xa0, 0x2c, 7, 0xa0, 0x62, 5, 0xa0, 0x48
    };
    append(code, result);
}
