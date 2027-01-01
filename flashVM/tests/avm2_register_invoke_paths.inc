/* Copyright (c) 2027 bhgv
 * EN: Assemble a caller diamond whose chosen call feeds a common continuation.
 * RU: Собирать ветви вызывающего, где результат выбранного вызова нужен общему продолжению.
 */


/* EN: Append a diamond to code. Both arms define slot 8, only the fallthrough
 * writes slot 9, and the final call reads the merged slot 8 or the guarded
 * string. The normal branch alternates with the loop counter.
 * RU: Добавить ветвление в code. Обе ветви задают слот 8, только проход
 * прямо меняет слот 9. Последний вызов читает общий слот 8 либо строку
 * с проверкой. Обычная ветвь чередуется по счётчику цикла. */
void invoke_forward_path(Bytes &code, InvokeCase test)
{
    size_t taken;
    if (test == InvokeForwardNaN)
    {
        const unsigned char zero_div_zero[] = {0x24, 0, 0x24, 0, 0xa3, 0x24, 1};
        append(code, zero_div_zero);
        taken = branch(code, 0x0c);
    }
    else
    {
        const unsigned char parity[] = {0xd3, 0x24, 1, 0xa8};
        append(code, parity);
        taken = branch(code, test == InvokeForwardOne ? 0x12 : 0x11);
    }
    const unsigned char left[] = {0xd0, 0x62, 4, 0x62, 5, 0x62, 6, 0x44, 1, 3, 0x63, 8};
    append(code, left);
    if (test != InvokeForwardMiss)
    {
        const unsigned char optional[] = {0x24, 99, 0x63, 9};
        append(code, optional);
    }
    const size_t join = branch(code, 0x10);
    link(code, taken, code.size());
    const unsigned char right[] = {0xd0, 0x62, 4, 0x62, 6, 0x62, 6, 0x44, 1, 3, 0x63, 8};
    append(code, right);
    link(code, join, code.size());
    const unsigned char tail[] = {0xd0, 0x62, static_cast<unsigned char>(test == InvokeForwardMiss ? 9 : 8),
        0x62, 5, 0x62, 6, 0x44, 1, 3, 0x63, 7};
    append(code, tail);
}


/* EN: Carry the fractional accumulator across a span that exceeds one native
 * work quantum. Locals 3 and 11 hold branch parity and the outer loop count.
 * RU: Сохранить дробную сумму в участке длиннее машинного кванта работы.
 * Локальные 3 и 11 хранят чётность ветвления и повторы внешнего цикла. */
void invoke_resumed_paths(Bytes &code, InvokeCase test)
{
    const InvokeCase diamond = test == InvokeResumeNaN ? InvokeForwardNaN : InvokeForwardZero;
    for (size_t i = 0; i < 136; ++i)
    {
        invoke_forward_path(code, diamond);
        const unsigned char accumulate[] = {0x62, 10, 0x62, 7, 0xa0, 0x63, 10, 0xc2, 3};
        append(code, accumulate);
    }
    const unsigned char publish[] = {0x62, 10, 0x63, 7};
    append(code, publish);
}
