/* Copyright (c) 2026 bhgv
 * EN: Lower borrowed numeric and string tokens to FIR constants.
 * RU: Понижать заимствованные числовые и строковые токены в константы FIR.
 */


/* EN: Lower the current decimal token. FIR checks the range of real literals.
 * Preserve exact int32 admission for whole literals. Stage nothing on failure.
 * RU: Понизить текущий десятичный токен. Диапазон вещественных чисел проверяет FIR.
 * Для целых сохранить точную проверку int32. При ошибке не выдавать результат. */
void emit_number(void)
{
    char literal[AVM1_VIEW_SOURCE_MAX + 1];
    unsigned long number = 0;
    int index;
    int value;
    S_GetString(S_Pos, S_Len, literal, sizeof(literal) - 1);
    if (strpbrk(literal, ".eE"))
    {
        value = values++;
        append("    %%v%d: f64 = const.f64 %s\n", value, literal);
        push(value);
        return;
    }
    for (index = 0; index < S_Len; index++)
    {
        unsigned digit = (unsigned)(literal[index] - '0');
        if (number > (2147483647UL - digit) / 10)
        {
            failed = 1;
            return;
        }
        number = number * 10 + digit;
    }
    value = values++;
    append("    %%v%d: i32 = const.i32 %lu\n", value, number);
    push(value);
}

/* EN: Copy validated token quoting into FIR within its literal capacity.
 * RU: Скопировать проверенный строковый токен в пределах размера литерала FIR. */
void emit_string(void)
{
    char literal[258];
    int index;
    int value;
    if (S_Len > 257)
    {
        failed = 1;
        return;
    }
    for (index = 0; index < S_Len; index++)
    {
        literal[index] = (char)S_CurrentCh(S_Pos + index);
    }
    literal[index] = 0;
    value = values++;
    append("    %%v%d: string = const.string %s\n", value, literal);
    push(value);
}
