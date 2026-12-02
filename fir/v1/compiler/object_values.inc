/* Copyright (c) 2026 bhgv
 * EN: Encode private FIR values as function registers or generated variables.
 * RU: Записать внутренние значения FIR как регистры функции или служебные переменные.
 */

/* EN: Return the function's register count, including reserved register zero.
 * RU: Вернуть размер банка регистров функции, включая резервный нулевой регистр. */
static unsigned register_count(const FirModule *m)
{
    if (!m->avm1_frame || m->value_count <= 0)
    {
        return 0;
    }
    unsigned values = (unsigned)m->value_count;
    return values < FIR_AVM1_REGISTER_LIMIT ? values + 1 : FIR_AVM1_REGISTER_LIMIT;
}


/* EN: Map a verified value index in m to its register or zero for a variable.
 * RU: Сопоставить номер значения в m с регистром или нулём для переменной. */
static unsigned value_register(const FirModule *m, int index)
{
    if (m->avm1_frame && index >= 0 && (unsigned)index < FIR_AVM1_REGISTER_LIMIT - 1)
    {
        return (unsigned)index + 1;
    }
    return 0;
}


/* EN: Append the generated variable name for index in module m to b.
 * Encode every module-name byte as two hex digits. AVM1 variable names must
 * not reinterpret an accepted module separator as a property/target path.
 * Fixed-width encoding is injective, including dots, underscores and case.
 * The dollar prefix cannot overlap legacy names beginning with __fir1_.
 * RU: Записать в b имя переменной значения index модуля m. Две шестнадцатеричные
 * цифры на байт сохраняют различия без использования разделителей путей AVM1. */
static void variable(Bytes *b, const FirModule *m, int index)
{
    static const char digits[] = "0123456789abcdef";
    char name[FIR_TEXT * 2 + 40];
    const unsigned char *module = (const unsigned char *)m->module + 1;
    size_t used = 0;
    const char prefix[] = "__fir1$";
    memcpy(name, prefix, sizeof(prefix) - 1);
    used = sizeof(prefix) - 1;
    while (*module)
    {
        unsigned byte_value = *module++;
        name[used++] = digits[byte_value >> 4];
        name[used++] = digits[byte_value & 15];
    }
    /* Verified module names and SSA indices fit the spelling plus this suffix. */
    snprintf(name + used, sizeof(name) - used, "_value_%d", index);
    text(b, name);
}


/* EN: Append an AVM1 read of FIR value index in m to the action buffer b.
 * RU: Записать в b чтение значения FIR с номером index из m. */
static void load(Bytes *b, const FirModule *m, int index)
{
    unsigned slot = value_register(m, index);
    if (slot)
    {
        byte(b, 0x96); /* Push */
        word(b, 2);
        byte(b, FIR_AVM1_PUSH_REGISTER);
        byte(b, slot);
    }
    else
    {
        variable(b, m, index);
        byte(b, 0x1c); /* GetVariable */
    }
}


/* EN: Append a write to private slot in b and consume the staged stack value.
 * RU: Записать в b сохранение вершины стека в регистр slot со снятием значения. */
static void save_register(Bytes *b, unsigned slot)
{
    byte(b, FIR_AVM1_STORE_REGISTER);
    word(b, 1);
    byte(b, slot);
    byte(b, 0x17); /* Pop */
}


/* EN: Copy source to an already declared private FIR cell in m.
 * Append reads and writes to b without retaining operands on the stack.
 * RU: Скопировать source в объявленную ячейку FIR модуля m. Записать в b
 * чтение и запись без оставления операндов на стеке. */
static void store(Bytes *b, const FirModule *m, int cell, int source)
{
    unsigned slot = value_register(m, cell);
    if (slot)
    {
        load(b, m, source);
        save_register(b, slot);
    }
    else
    {
        variable(b, m, cell);
        load(b, m, source);
        byte(b, 0x1d); /* SetVariable */
    }
}
