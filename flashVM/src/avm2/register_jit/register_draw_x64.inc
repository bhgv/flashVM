/* Copyright (c) 2027 bhgv
 * EN: Compile pure Graphics argument trees into leaf functions sharing one RX page set per method.
 * RU: Компилировать чистые выражения Graphics в функции с общими RX-страницами метода.
 */


/* EN: Recover one complete postfix expression within the poll interval. Only
 * guarded Numbers reach convert_d, so this conversion needs no machine code.
 * RU: Найти целое постфиксное выражение в интервале опроса. До convert_d
 * доходят только проверенные Number, поэтому преобразование не требует кода. */
bool draw_operand_start(const Instruction *code, size_t pc, fvm_pen::Operation pen, size_t &cursor,
                        size_t producer = 0, bool numeric = false)
{
    size_t needed = 1;
    while (needed)
    {
        if (!cursor || pc - cursor >= FVM_JIT_POLL_MASK)
        {
            return false;
        }
        if (producer && cursor == producer + 1)
        {
            --cursor;
            return needed == 1;
        }
        const Instruction &ins = code[--cursor];
        const unsigned int op = ins.opcode;
        if (draw_source(ins, pen) || (numeric && number_literal(op)))
        {
            --needed;
        }
        else if (pen == fvm_pen::None && !numeric)
        {
            return false;
        }
        else if (op == Add || op == Subtract || op == Multiply || op == Divide)
        {
            ++needed;
        }
        else if (op != Negate && !(op == Coerce && ins.index == NumberType))
        {
            return false;
        }
    }
    return true;
}


/* EN: Identify a local receiver or its public graphics property and argument boundaries.
 * RU: Найти получателя в локальной переменной либо её публичном свойстве graphics и границы аргументов. */
size_t draw_arguments(const FVM_AVM2Movie &movie, const Instruction *code, size_t pc,
                      fvm_pen::Operation pen, size_t *ends)
{
    size_t cursor = pc;
    for (size_t arg = code[pc].arguments; arg; --arg)
    {
        ends[arg - 1] = cursor;
        if (!draw_operand_start(code, pc, pen, cursor))
        {
            return pc;
        }
    }
    if (pen != fvm_pen::None && cursor && code[cursor - 1].opcode == GetProperty)
    {
        const Property &key = movie.properties[code[--cursor].index];
        if (!register_public_binding(movie, key) || !core_name(key.member, "graphics"))
        {
            return pc;
        }
    }
    return cursor && code[cursor - 1].opcode == GetLocal ? cursor - 1 : pc;
}


/* EN: Fold whole local assignments only. Keep the receiver invariant and earlier sites intact.
 * RU: Включать только целые присваивания. Не менять получателя и не перекрывать предыдущие участки. */
size_t draw_prefix(const Instruction *code, const RegisterDirectSite &site, size_t floor)
{
    size_t begin = site.first;
    while (begin > floor && code[begin - 1].opcode == SetLocal &&
           code[begin - 1].index != code[site.first].index)
    {
        size_t cursor = begin - 1;
        if (!draw_operand_start(code, site.call, site.pen, cursor) || cursor < floor)
        {
            break;
        }
        begin = cursor;
    }
    return begin;
}


/* [GC:] EN: Read a verified local relative to rdi. Return zero before using a non-Number
 * or a value with a metatable. Literal bits contain no managed addresses.
 * RU: Прочитать локальную переменную относительно rdi. Вернуть ноль при другом типе или
 * метатаблице. В биты константы не попадают адреса объектов сборщика. */
bool draw_load(register_x64::Bytes &bytes, const Instruction &ins, unsigned int reg, DrawLoopInputs *inputs)
{
    using namespace register_x64;
    if (ins.opcode == GetLocal)
    {
        if (inputs && inputs->cells[ins.index])
        {
            return draw_cell(bytes, *inputs, ins.index, reg);
        }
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


/* EN: Reserve high registers for destinations first. Use spare registers for
 * repeated loads, including reads of a local before its first assignment.
 * RU: Сначала выделить старшие регистры для результатов. В свободных держать
 * повторные чтения, включая исходное значение до первого присваивания. */
struct DrawRegisters
{
    size_t index[FVM_DRAW_SAVED]; /* Logical local for each high register. */
    bool valid[FVM_DRAW_SAVED]; /* Value already guarded or computed. */
    unsigned int count; /* Assigned and read-only slots together. */
    bool forwarded; /* A consumer used a preceding assignment. */
    DrawLoopInputs *inputs; /* Optional producer for the first read of a local. */
};


/* EN: Find a resident local, or return the next slot.
 * RU: Найти регистр локальной переменной либо вернуть следующую позицию. */
unsigned int draw_slot(const DrawRegisters &regs, size_t index)
{
    unsigned int slot = 0;
    while (slot < regs.count && regs.index[slot] != index)
    {
        ++slot;
    }
    return slot;
}


/* EN: Allocate each distinct output once, even across repeated assignments.
 * RU: Отвести одно место на каждый результат даже при нескольких присваиваниях. */
bool draw_registers(DrawRegisters &regs, RegisterDrawLeaf &plan, const Instruction *code)
{
    for (size_t i = plan.first; i < plan.receiver; ++i)
    {
        if (code[i].opcode == SetLocal && draw_slot(regs, code[i].index) == regs.count)
        {
            if (regs.count == FVM_DRAW_SAVED || code[i].index > FVM_INT32_MAX_LONG)
            {
                return false;
            }
            regs.index[regs.count++] = code[i].index;
            plan.targets[plan.stores++] = static_cast<unsigned int>(code[i].index);
        }
    }
    for (size_t i = plan.first; i < plan.call && regs.count < FVM_DRAW_SAVED; ++i)
    {
        if (i == plan.receiver || code[i].opcode != GetLocal || draw_slot(regs, code[i].index) != regs.count)
        {
            continue;
        }
        for (size_t j = i + 1; j < plan.call; ++j)
        {
            if (j != plan.receiver && code[j].opcode == GetLocal && code[j].index == code[i].index)
            {
                regs.index[regs.count++] = code[i].index;
                break;
            }
        }
    }
    return true;
}


/* EN: Copy a scalar between a low expression register and a high local register.
 * RU: Перенести число между младшим регистром выражения и старшим регистром локальной переменной. */
void draw_copy(register_x64::Bytes &bytes, unsigned int low, unsigned int high, bool save)
{
    bytes.push_back(0x66);
    bytes.push_back(save ? 0x44 : 0x41);
    bytes.push_back(0x0f);
    bytes.push_back(0x28); /* movapd */
    bytes.push_back(static_cast<unsigned char>(0xc0 | (save ? (high << 3) | low : (low << 3) | high)));
}


/* EN: Keep the exact ABC order. Negation flips only the sign bit, including
 * negative zero. Never read a saved register before its defining store.
 * RU: Сохранить порядок ABC. Смена знака инвертирует только знаковый бит,
 * включая минус ноль. Не читать сохранённый регистр до его определения. */
bool draw_expression(register_x64::Bytes &bytes, const Instruction *code, size_t &cursor, size_t end,
                     DrawRegisters &regs, const RegisterDrawLeaf &plan, bool prefix, bool compare = false,
                     unsigned int live = 0, bool scalar = false)
{
    using namespace register_x64;
    while (cursor < end)
    {
        const Instruction &ins = code[cursor++];
        const unsigned int op = ins.opcode;
        if (op == SetLocal)
        {
            const unsigned int slot = draw_slot(regs, ins.index);
            if (!prefix || live != 1 || slot >= plan.stores)
            {
                return false;
            }
            draw_copy(bytes, 0, slot, true);
            regs.valid[slot] = true;
            live = 0;
        }
        else if (draw_source(ins, static_cast<fvm_pen::Operation>(plan.pen)) || ((compare || scalar) && number_literal(ins.opcode)))
        {
            if (live == FVM_DRAW_XMM_COUNT)
            {
                return false;
            }
            const unsigned int slot = op == GetLocal ? draw_slot(regs, ins.index) : regs.count;
            if (slot < regs.count && regs.valid[slot])
            {
                draw_copy(bytes, live, slot, false);
                regs.forwarded = regs.forwarded || slot < plan.stores;
            }
            else if (!draw_load(bytes, ins, live, regs.inputs))
            {
                return false;
            }
            else if (slot < regs.count && slot >= plan.stores)
            {
                draw_copy(bytes, live, slot, true);
                regs.valid[slot] = true;
            }
            ++live;
        }
        else if ((compare || scalar) && (op == Increment || op == Decrement))
        {
            if (!live || live == FVM_DRAW_XMM_COUNT)
            {
                return false;
            }
            /* EN: Materialize 1.0 in the free register above the expression.
             * RU: Загрузить 1,0 в свободный регистр над выражением. */
            const unsigned char one[] = {0x48, 0xb8, 0, 0, 0, 0, 0, 0, 0xf0, 0x3f, 0x66, 0x48, 0x0f, 0x6e};
            append(bytes, one);
            bytes.push_back(static_cast<unsigned char>(0xc0 | (live << 3)));
            bytes.push_back(0xf2);
            bytes.push_back(0x0f);
            bytes.push_back(op == Increment ? 0x58 : 0x5c);
            bytes.push_back(static_cast<unsigned char>(0xc0 | ((live - 1) << 3) | live));
        }
        else if (op == Negate)
        {
            if (!live || live == FVM_DRAW_XMM_COUNT)
            {
                return false;
            }
            const unsigned char sign[] = {0x48, 0xb8, 0, 0, 0, 0, 0, 0, 0, 0x80, 0x66, 0x48, 0x0f, 0x6e};
            const unsigned char flip[] = {0x66, 0x0f, 0x57}; /* xorpd */
            append(bytes, sign);
            bytes.push_back(static_cast<unsigned char>(0xc0 | (live << 3)));
            append(bytes, flip);
            bytes.push_back(static_cast<unsigned char>(0xc0 | ((live - 1) << 3) | live));
        }
        else if (op != Coerce)
        {
            if (live < 2)
            {
                return false;
            }
            --live;
            const unsigned char binary[] = {0xf2, 0x0f}; /* scalar SSE2 */
            append(bytes, binary);
            bytes.push_back(op == Add ? 0x58 : op == Subtract ? 0x5c : op == Multiply ? 0x59 : 0x5e);
            bytes.push_back(static_cast<unsigned char>(0xc0 | ((live - 1) << 3) | live));
        }
    }
    return live == (prefix ? 0U : compare ? 2U : 1U);
}


/* EN: Store a resident scalar directly, without copying it back through xmm0.
 * RU: Сохранить число из старшего регистра без промежуточного копирования в xmm0. */
void draw_store_high(register_x64::Bytes &bytes, unsigned int slot, size_t offset)
{
    const unsigned char store[] = {0xf2, 0x44, 0x0f, 0x11}; /* movsd [rsi+disp8],xmm8+slot */
    register_x64::append(bytes, store);
    bytes.push_back(static_cast<unsigned char>(0x46 | (slot << 3)));
    bytes.push_back(static_cast<unsigned char>(offset));
}


/* EN: Write only native arguments and final local values to the private result.
 * RU: Выгрузить в частный буфер только аргументы и конечные значения локальных переменных. */
bool emit_draw_leaf(register_x64::Bytes &bytes, const Instruction *code, RegisterDrawLeaf &plan,
                    const size_t *ends, DrawLoopInputs *inputs)
{
    using namespace register_x64;
    const unsigned char entry[] = {FVM_JIT_ENDBR_0, FVM_JIT_ENDBR_1, FVM_JIT_ENDBR_2, FVM_JIT_ENDBR_3};
    const unsigned char store[] = {0xf2, 0x0f, 0x11, 0x46}; /* movsd [rsi+disp8],xmm0 */
    const unsigned char done[] = {0xb8, 1, 0, 0, 0, FVM_JIT_RET}; /* mov eax,1, ret */
    DrawRegisters regs = {};
    regs.inputs = inputs;
    size_t cursor = plan.first;
    append(bytes, entry);
    if (!draw_registers(regs, plan, code) || !draw_expression(bytes, code, cursor, plan.receiver, regs, plan, true))
    {
        return false;
    }
    ++cursor;
    if (code[cursor].opcode == GetProperty)
    {
        ++cursor;
    }
    for (size_t arg = 0; arg < code[plan.call].arguments; ++arg)
    {
        if (ends[arg] == cursor + 1 && code[cursor].opcode == GetLocal)
        {
            const unsigned int slot = draw_slot(regs, code[cursor].index);
            if (slot < regs.count && regs.valid[slot])
            {
                draw_store_high(bytes, slot, arg * sizeof(double));
                regs.forwarded = regs.forwarded || slot < plan.stores;
                ++cursor;
                continue;
            }
        }
        if (!draw_expression(bytes, code, cursor, ends[arg], regs, plan, false))
        {
            return false;
        }
        append(bytes, store);
        bytes.push_back(static_cast<unsigned char>(arg * sizeof(double)));
    }
    if ((plan.stores && !regs.forwarded) || (inputs && !inputs->used))
    {
        return false;
    }
    for (unsigned int i = 0; i < plan.stores; ++i)
    {
        draw_store_high(bytes, i, offsetof(RegisterDrawOutput, locals) + i * sizeof(double));
    }
    append(bytes, done);
    return true;
}


/* EN: Keep the original call site available when the longer speculative entry
 * cannot run. A failed compilation never leaves partial executable bytes.
 * RU: Сохранить исходный вход к вызову при отказе длинного участка.
 * При ошибке компиляции не оставлять в коде незаконченные инструкции. */
bool record_draw_leaf(FVM_JitCode &parent, FVM_JitCode *&group, register_x64::Bytes &bytes,
                      const Instruction *code, RegisterDirectSite &site, size_t receiver, const size_t *ends,
                      DrawLoopInputs *inputs = 0)
{
    const size_t start = bytes.size();
    RegisterDrawLeaf plan = {};
    plan.first = static_cast<unsigned int>(site.first);
    plan.call = static_cast<unsigned int>(site.call);
    plan.pen = static_cast<unsigned int>(site.pen);
    plan.entry = static_cast<unsigned int>(start);
    plan.receiver = static_cast<unsigned int>(receiver);
    if (!emit_draw_leaf(bytes, code, plan, ends, inputs) || bytes.size() > FVM_JIT_MAX_CODE_BYTES)
    {
        bytes.resize(start);
        return false;
    }
    if (!group)
    {
        parent.blocks.push_back(FVM_JitBlock(0, site.first));
        group = new FVM_JitCode;
        parent.blocks.back().code = group;
    }
    const size_t offset = group->source.size();
    group->source.resize(offset + sizeof(plan));
    std::memcpy(group->source.begin() + offset, &plan, sizeof(plan));
    site.leaf = FVM_DRAW_LEAF_MARK | static_cast<unsigned int>(offset);
    return true;
}
