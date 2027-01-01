/* Copyright (c) 2027 bhgv
 * EN: Assemble staged updates and saved predicates for aliased containers.
 * RU: Собирать поэтапные обновления и сохранённые условия для ссылок на общий контейнер.
 */


/* EN: Stage the read and arithmetic in locals like the native AS3 compiler.
 * RU: Сохранить чтение и арифметику в локальных, как нативный компилятор AS3. */
Bytes staged_update(Action action)
{
    const unsigned char read[] = {0xd2, 0x24, static_cast<unsigned char>(action == LinearReadMiss ? 4 : 1),
                                  0x66, 3, 0x63, 4};
    Bytes code(read, read + sizeof(read));
    for (size_t i = 0; i < 8; ++i)
    {
        const unsigned char add[] = {0x62, 4, 0x24, 1, 0xa0, 0x63, 4};
        append(code, add);
    }
    const unsigned char slot = action == LinearWriteMiss ? 4 : 2;
    const unsigned char write[] = {0xd1, 0x24, slot, 0x62, 4, 0x61, 3, 0xd2, 0x24, slot, 0x66, 3, 0x48};
    append(code, write);
    return code;
}


/* EN: Keep the Boolean live after a staged increment through an aliased Array.
 * RU: Сохранить Boolean после индексного инкремента через псевдоним Array. */
Bytes stored_branch(Action action)
{
    const bool trampoline = action == StoredBranchReuse || action == StoredBranchNaN;
    const unsigned char prefix[] = {0x24, 0, 0x63, 4, 0xd3, 0x24, 0, 0xaf, 0x63, 5, 0x62, 5,
        static_cast<unsigned char>(trampoline ? 0x11 : 0x12)};
    Bytes code(prefix, prefix + sizeof(prefix));
    if (trampoline)
    {
        const unsigned char to_body[] = {4, 0, 0, 0x10}; /* iftrue body; jump join */
        append(code, to_body);
    }
    const size_t skip = code.size();
    code.insert(code.end(), 3, 0);
    const unsigned char increment[] = {0xd2, 0x24, 1, 0x66, 3, 0x63, 4,
        0x62, 4, 0x24, 1, 0xa0, 0x63, 4, 0xd1, 0x24, 1, 0x62, 4, 0x61, 3};
    append(code, increment);
    if (action == StoredBranchReadMiss)
    {
        const unsigned char miss[] = {0xd2, 0x24, 4, 0x66, 3, 0x73, 0x63, 4};
        append(code, miss); /* A hole after the first store must resume without redoing it. */
    }
    if (trampoline)
    {
        const unsigned char overwrite[] = {0x24, 2, 0x63, 5};
        append(code, overwrite); /* A scalar write to the Boolean local prevents fusion. */
    }
    const size_t distance = code.size() - (skip + 3);
    for (size_t byte = 0; byte < 3; ++byte)
    {
        code[skip + byte] = static_cast<unsigned char>(distance >> (8 * byte));
    }
    const unsigned char result[] = {0x62, 5, 0x2c, 5, 0xa0, 0xd2, 0x24, 1, 0x66, 3, 0xa0, 0x48};
    append(code, result);
    return code;
}
