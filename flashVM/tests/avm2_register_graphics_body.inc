/* Copyright (c) 2027 bhgv
 * EN: Assemble the source drawing fixture with an optional local exception handler.
 * RU: Собрать пример рисования с необязательным локальным обработчиком исключения.
 */


/* EN: Cover only the faulting call, so a wrong PC cannot reach this handler.
 * Discard the exception and print the sum of the two assigned coordinates.
 * RU: Защитить только сам вызов, чтобы ошибочная позиция не попала в обработчик.
 * Удалить исключение со стека и вывести сумму двух присвоенных координат. */
void graphics_body(Bytes &abc, Bytes &code, PenCase test, size_t fault)
{
    const size_t handler = code.size();
    if (test == PenCaught)
    {
        const unsigned char recover[] = {0x29, 0xd0, 0x30, 0x5d, 1, 0x62, 7, 0x62, 5, 0xa0, 0x4f, 1, 1, 0x47};
        append(code, recover);
    }
    body(abc, 0, 9, test == PenPressure || test == PenSpill ? 17 : 8, 0, 1, &code[0], code.size());
    if (test == PenCaught)
    {
        abc.resize(abc.size() - 2);
        u30(abc, 1);
        u30(abc, fault);
        u30(abc, fault + 3);
        u30(abc, handler);
        u30(abc, 0);
        u30(abc, 0);
        u30(abc, 0);
    }
}
