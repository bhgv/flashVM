/* Copyright (c) 2027 bhgv
 * EN: Compile pure Graphics argument trees into leaf functions sharing one RX page set per method.
 * RU: Компилировать чистые выражения Graphics в функции с общими RX-страницами метода.
 */


/* EN: Walk one call backwards, recording the end of each argument. Reject nonnumeric
 * sources, side effects and intervals that always span a poll. Return the receiver PC.
 * RU: Определить концы аргументов обратным проходом до позиции получателя. Отвергнуть
 * побочные эффекты, нечисловые источники и интервалы длиннее периода опроса. */
size_t draw_arguments(const Instruction *code, size_t pc, fvm_pen::Operation pen, size_t *ends)
{
    size_t cursor = pc;
    for (size_t arg = code[pc].arguments; arg; --arg)
    {
        ends[arg - 1] = cursor;
        size_t needed = 1;
        while (needed)
        {
            if (!cursor || pc - cursor >= FVM_JIT_POLL_MASK)
            {
                return pc;
            }
            const Instruction &ins = code[--cursor];
            const unsigned int op = ins.opcode;
            if (draw_source(ins, pen))
            {
                --needed;
            }
            else if (pen != fvm_pen::None && (op == Add || op == Subtract || op == Multiply || op == Divide))
            {
                ++needed;
            }
            else
            {
                return pc;
            }
        }
    }
    return cursor && code[cursor - 1].opcode == GetLocal ? cursor - 1 : pc;
}


/* [GC:] EN: Read a verified local relative to rdi. Return zero before using a non-Number
 * or a value with a metatable. Literal bits contain no managed addresses.
 * RU: Прочитать локальную переменную относительно rdi. Вернуть ноль при другом типе или
 * метатаблице. В биты константы не попадают адреса объектов сборщика. */
bool draw_load(register_x64::Bytes &bytes, const Instruction &ins, unsigned int reg)
{
    using namespace register_x64;
    if (ins.opcode == GetLocal)
    {
        if (ins.index >= FVM_INT32_MAX_LONG / sizeof(FVM_Value) || sizeof(FVM_ValueType) != sizeof(uint32_t))
        {
            return false;
        }
        const uint32_t base = static_cast<uint32_t>(ins.index * sizeof(FVM_Value));
        const unsigned char tag[] = {0x83, 0xbf}; /* cmp dword [rdi+disp32],Number */
        const unsigned char miss[] = {0x74, 3, 0x31, 0xc0, FVM_JIT_RET}; /* je +3, xor eax,eax, ret */
        const unsigned char meta[] = {0x48, 0x83, 0xbf}; /* cmp qword [rdi+disp32],0 */
        const unsigned char load[] = {0xf2, 0x0f, 0x10}; /* movsd xmm,[rdi+disp32] */
        append(bytes, tag);
        word(bytes, base + offsetof(FVM_Value, type));
        bytes.push_back(FVM_VALUE_NUMBER);
        append(bytes, miss);
        append(bytes, meta);
        word(bytes, base + offsetof(FVM_Value, metatable));
        bytes.push_back(0);
        append(bytes, miss);
        append(bytes, load);
        bytes.push_back(static_cast<unsigned char>(0x87 | (reg << 3)));
        word(bytes, base + offsetof(FVM_Value, number));
        return true;
    }
    if (ins.literal.type != FVM_VALUE_NUMBER || ins.literal.metatable)
    {
        return false;
    }
    uint64_t bits;
    std::memcpy(&bits, &ins.literal.number, sizeof(bits));
    const unsigned char immediate[] = {0x48, 0xb8}; /* movabs rax,imm64 */
    const unsigned char transfer[] = {0x66, 0x48, 0x0f, 0x6e}; /* movq xmm,rax */
    append(bytes, immediate);
    word(bytes, static_cast<uint32_t>(bits));
    word(bytes, static_cast<uint32_t>(bits >> 32));
    append(bytes, transfer);
    bytes.push_back(static_cast<unsigned char>(0xc0 | (reg << 3)));
    return true;
}


/* EN: Allocate xmm0..7 in evaluation order. Keep subtraction and division ordered.
 * Only final doubles leave the registers, through the private result array in rsi.
 * RU: Распределять xmm0..7 в порядке вычисления без перестановки операндов. Через
 * rsi выгружать в частный массив только конечные числа аргументов. */
bool emit_draw_leaf(register_x64::Bytes &bytes, const Instruction *code,
                    const RegisterDirectSite &site, const size_t *ends)
{
    using namespace register_x64;
    const unsigned char entry[] = {FVM_JIT_ENDBR_0, FVM_JIT_ENDBR_1, FVM_JIT_ENDBR_2, FVM_JIT_ENDBR_3};
    const unsigned char store[] = {0xf2, 0x0f, 0x11, 0x46}; /* movsd [rsi+disp8],xmm0 */
    const unsigned char done[] = {0xb8, 1, 0, 0, 0, FVM_JIT_RET}; /* mov eax,1, ret */
    append(bytes, entry);
    size_t cursor = site.first + 1;
    for (size_t arg = 0; arg < code[site.call].arguments; ++arg)
    {
        unsigned int live = 0;
        while (cursor < ends[arg])
        {
            const Instruction &ins = code[cursor++];
            if (draw_source(ins, site.pen))
            {
                if (live == FVM_DRAW_XMM_COUNT || !draw_load(bytes, ins, live))
                {
                    return false;
                }
                ++live;
                continue;
            }
            if (live < 2)
            {
                return false;
            }
            --live;
            const unsigned int op = ins.opcode;
            const unsigned char binary[] = {0xf2, 0x0f}; /* scalar SSE2 */
            append(bytes, binary);
            bytes.push_back(op == Add ? 0x58 : op == Subtract ? 0x5c : op == Multiply ? 0x59 : 0x5e);
            bytes.push_back(static_cast<unsigned char>(0xc0 | ((live - 1) << 3) | live));
        }
        if (live != 1)
        {
            return false;
        }
        append(bytes, store);
        bytes.push_back(static_cast<unsigned char>(arg * sizeof(double)));
    }
    append(bytes, done);
    return true;
}
