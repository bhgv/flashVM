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

/* EN: Save f(12, 8, 4) and f(previous, 4, 4) in locals 8 and 9.
 * On the guard case local 7 is a Number-like string only consumed later.
 * RU: Сохранить два зависимых вызова в слотах 8 и 9. В проверке отказа
 * строка из слота 7 используется только следующим вызовом. */
void invoke_stored_prefix(Bytes &code, InvokeCase test)
{
    if (test == InvokeStoredGuard)
    {
        const unsigned char string[] = {0x2c, 8, 0x63, 7};
        append(code, string);
    }
    const unsigned char stores[] = {
        0xd0, 0x62, 4, 0x62, 5, 0x62, 6, 0x44, 1, 3, 0x63, 8,
        0xd0, 0x62, 8, 0x62, 6, 0x62, 6, 0x44, 1, 3, 0x63, 9};
    append(code, stores);
}


/* EN: Consume the last unboxed local as an argument to f. The NaN case
 * compares the result of zero divided by zero, and the guard uses a string.
 * RU: Передать последнее число функции f. В случае NaN вычислить ноль
 * делённый на ноль, в случае отказа передать строку. */
void invoke_stored_result(Bytes &code, InvokeCase test)
{
    unsigned char value[] = {0xd0, 0x62, 9, 0x62, 5, 0x62, 6, 0x44, 1, 3};
    if (test == InvokeStoredGuard)
    {
        value[2] = 7;
    }
    if (test == InvokeStoredNaN)
    {
        value[3] = value[5] = 0x24;
        value[4] = value[6] = 0;
    }
    append(code, value);
}


/* EN: Make both earlier assignments observable at the consumer. Routing a
 * numeric comparison must preserve the branch choice and both local writes.
 * RU: Проверить видимость обоих присваиваний после участка. Сравнение
 * должно сохранить выбранную ветвь и значения локальных переменных. */
void invoke_stored_consumer(Bytes &code, InvokeCase test)
{
    if (test == InvokeStoredBranch || test == InvokeStoredNaN)
    {
        const unsigned char limit[] = {0x24, 7};
        append(code, limit);
        const size_t taken = branch(code, test == InvokeStoredNaN ? 0x0c : 0x15);
        const unsigned char no[] = {0x24, 5};
        append(code, no);
        const size_t end = branch(code, 0x10);
        link(code, taken, code.size());
        const unsigned char yes[] = {0x24, 9};
        append(code, yes);
        link(code, end, code.size());
    }
    const unsigned char total[] = {0x62, 8, 0xa0, 0x62, 9, 0xa0};
    append(code, total);
}
