/* Copyright (c) 2027 bhgv
 * EN: Connect an x64 loop exit to a numeric Graphics leaf. Keep the ordinary
 * call entry for jumps, partial execution and failed guards.
 * RU: Связать выход цикла x64 с числовым вызовом Graphics. Оставить штатный
 * вход для переходов, прерывания цикла и отказа проверок.
 */


/* EN: Borrow the compiler's local map only while encoding one successor.
 * RU: Заимствовать карту локальных переменных при генерации одного продолжения. */
struct DrawLoopInputs
{
    const size_t *cells;        /* One-based, zero means use the rooted frame. */
    const unsigned char *homes; /* Serialized register descriptions, never embedded in RX. */
    bool binary64;              /* Eight-byte stride for both lanes of mixed loops. */
    bool used;                  /* Do not generate an exit that reads no loop output. */
};


/* EN: The third SysV argument in rdx points at completed transfer cells.
 * Convert the signed low dword of a word lane, even in a mixed frame.
 * RU: Третий параметр SysV в rdx указывает на готовые ячейки переноса.
 * Для Int32 преобразовать знаковое младшее слово, в том числе в смешанном кадре. */
bool draw_cell(register_x64::Bytes &bytes, DrawLoopInputs &inputs, size_t index, unsigned int reg)
{
    const size_t cell = inputs.cells[index];
    RegisterHome home;
    std::memcpy(&home, inputs.homes + (cell - 1) * sizeof(home), sizeof(home));
    const size_t stride = inputs.binary64 ? sizeof(double) : sizeof(int32_t);
    if (cell > FVM_INT32_MAX_LONG / stride)
    {
        return false;
    }
    const unsigned char scalar[] = {0xf2, 0x0f};
    register_x64::append(bytes, scalar);
    bytes.push_back(!inputs.binary64 || home.word ? 0x2a : 0x10); /* cvtsi2sd or movsd */
    bytes.push_back(static_cast<unsigned char>(0x82 | (reg << 3))); /* xmm,[rdx+disp32] */
    register_x64::word(bytes, static_cast<uint32_t>(cell * stride));
    inputs.used = true;
    return true;
}
