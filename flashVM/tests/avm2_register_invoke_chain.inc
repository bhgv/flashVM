/* Copyright (c) 2027 bhgv
 * EN: Assemble neighboring, dependent AVM2 calls in the caller's expression.
 * RU: Собрать соседние зависимые вызовы AVM2 в выражении вызывающего метода.
 */


/* EN: Evaluate f(f(12, 8, 4), 8, 4) + 2. A string at the outer call tests
 * type failure after the inner value would already have been evaluated.
 * RU: Вычислить f(f(12, 8, 4), 8, 4) + 2. Строка во внешнем вызове
 * проверяет отказ по типу после вычисления внутреннего результата. */
void invoke_dependent_value(Bytes &code, bool guard)
{
    const unsigned char inner[] = {0xd0, 0xd0, 0x62, 4, 0x62, 5, 0x62, 6, 0x44, 1, 3};
    unsigned char outer[] = {0x62, 5, 0x62, 6, 0x44, 1, 3, 0x24, 2, 0xa0};
    if (guard)
    {
        outer[0] = 0x2c;
        outer[1] = 8; /* "24", so the arithmetic method still returns a Number. */
    }
    append(code, inner);
    append(code, outer);
}
