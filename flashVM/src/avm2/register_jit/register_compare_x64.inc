/* Copyright (c) 2027 bhgv
 * EN: Keep arithmetic, comparison and Boolean consumers in one AMD64 leaf.
 * RU: Удерживать арифметику, сравнение и обработку флага в одном участке AMD64.
 */


/* EN: Normalize an ordered or unordered branch to its positive comparison.
 * Set invert for a complementary edge, including unordered operands.
 * RU: Свести условный переход к положительному сравнению. Для обратной
 * ветви с учётом неупорядоченных операндов выставить invert. */
static Opcode compare_kind(Opcode op, bool &invert)
{
    invert = (op >= IfNotLessThan && op <= IfNotGreaterEqual) || op == IfNotEqual || op == IfStrictNotEqual;
    switch (op)
    {
    case IfNotLessThan: case IfLessThan: return LessThan;
    case IfNotLessEqual: case IfLessEqual: return LessEqual;
    case IfNotGreaterThan: case IfGreaterThan: return GreaterThan;
    case IfNotGreaterEqual: case IfGreaterEqual: return GreaterEqual;
    case IfEqual: case IfNotEqual: return Equals;
    case IfStrictEqual: case IfStrictNotEqual: return StrictEquals;
    default: return op;
    }
}


/* EN: Decode the straight numeric path beginning at first. Accept complete
 * assignments and exactly two operands at the comparison. Bound speculative
 * scanning by the existing checkpoint interval. Leave dynamic equality to
 * the general test when there is no expression to forward.
 * RU: Разобрать числовой путь от first до сравнения двух операндов. Принимать
 * только полные присваивания в пределах интервала опроса. Для простого
 * динамического равенства сохранить общую проверку. */
static bool compare_numbers(const Instruction *code, size_t first, size_t length, RegisterCompareLeaf &plan)
{
    size_t live = 0;
    plan.values.receiver = static_cast<unsigned int>(first);
    for (size_t pc = first; pc + 1 < length && pc - first < FVM_JIT_POLL_MASK; ++pc)
    {
        const Instruction &ins = code[pc];
        const Opcode op = ins.opcode;
        if (op == GetLocal || number_literal(op))
        {
            ++live;
        }
        else if (live && (op == Negate || op == Increment || op == Decrement || (op == Coerce && ins.index == NumberType)))
        {
            continue;
        }
        else if (live >= 2 && (op == Add || op == Subtract || op == Multiply || op == Divide))
        {
            --live;
        }
        else if (live == 1 && op == SetLocal)
        {
            plan.values.receiver = static_cast<unsigned int>(pc + 1);
            live = 0;
        }
        else
        {
            bool invert;
            const Opcode kind = compare_kind(op, invert);
            if (live != 2 || kind < Equals || kind > GreaterEqual ||
                ((kind == Equals || kind == StrictEquals) && pc == first + 2 && op == kind))
            {
                return false;
            }
            plan.values.call = static_cast<unsigned int>(pc);
            if (op != kind)
            {
                plan.flags = FVM_COMPARE_DIRECT;
                if (invert)
                {
                    plan.flags |= FVM_TEST_NOT;
                }
            }
            return true;
        }
    }
    return false;
}


/* EN: Match a null/undefined definition and either order of the comparison
 * with a different local. No pointer to a guest value enters machine code.
 * RU: Связать определение null/undefined со сравнением в любом порядке
 * с другим слотом. В машинный код не попадают указатели на значения VM. */
static bool compare_empty(const Instruction *code, size_t first, size_t length, RegisterCompareLeaf &plan)
{
    const Instruction *p = code + first;
    if (first + 5 >= length || (p[0].opcode != PushNull && p[0].opcode != PushUndefined) ||
        p[1].opcode != SetLocal || p[2].opcode != GetLocal || p[3].opcode != GetLocal ||
        (p[4].opcode != Equals && p[4].opcode != StrictEquals) || p[2].index == p[3].index ||
        (p[2].index != p[1].index && p[3].index != p[1].index))
    {
        return false;
    }
    const size_t input = p[2].index == p[1].index ? p[3].index : p[2].index;
    if (input >= FVM_INT32_MAX_LONG / sizeof(FVM_Value) || sizeof(FVM_ValueType) != sizeof(uint32_t))
    {
        return false;
    }
    plan.input = static_cast<unsigned int>(input);
    plan.values.call = static_cast<unsigned int>(first + 4);
    plan.flags = FVM_COMPARE_NULL;
    return true;
}


/* EN: Emit an ordered SSE2 predicate into AL. Reversing the inputs for
 * less-than lets SETA/SETAE reject unordered pairs. Ordered equality must
 * explicitly clear the NaN case because UCOMISD sets ZF and PF together.
 * RU: Получить флаг в AL. Обмен операндов для меньшего позволяет SETA/SETAE
 * исключить NaN. Для равенства проверять PF, поскольку UCOMISD ставит и ZF. */
static void compare_sse(register_x64::Bytes &bytes, Opcode op)
{
    const unsigned char compare[] = {0x66, 0x0f, 0x2e}; /* ucomisd */
    const unsigned char ordered[] = {0x0f, 0x9b, 0xc1, 0x20, 0xc8}; /* setnp cl, and al,cl */
    register_x64::append(bytes, compare);
    bytes.push_back(op == LessThan || op == LessEqual ? 0xc8 : 0xc1);
    bytes.push_back(0x0f);
    const bool equal = op == Equals || op == StrictEquals;
    bytes.push_back(equal ? 0x94 : op == LessEqual || op == GreaterEqual ? 0x93 : 0x97);
    bytes.push_back(0xc0);
    if (equal)
    {
        register_x64::append(bytes, ordered);
    }
}


/* EN: Consume the two expressions directly from xmm0 and xmm1, or compare
 * a local tag with a literal. Return the raw and final flags together in EAX.
 * Save only the last numeric assignment to each visible destination.
 * RU: Сравнить значения xmm0 и xmm1 либо тег слота с литералом. Вернуть
 * исходный и конечный флаги в EAX. Выгрузить лишь последнюю запись каждого
 * видимого числового результата. */
static bool emit_compare_leaf(register_x64::Bytes &bytes, const Instruction *code, RegisterCompareLeaf &plan)
{
    using namespace register_x64;
    RegisterDrawLeaf &values = plan.values;
    const unsigned char entry[] = {FVM_JIT_ENDBR_0, FVM_JIT_ENDBR_1, FVM_JIT_ENDBR_2, FVM_JIT_ENDBR_3};
    append(bytes, entry);
    if (plan.flags & FVM_COMPARE_NULL)
    {
        const bool loose = code[values.call].opcode == Equals;
        const unsigned char tag[] = {0x83, 0xbf}; /* cmp dword [rdi+disp32],imm8 */
        append(bytes, tag);
        word(bytes, static_cast<uint32_t>(plan.input * sizeof(FVM_Value) + offsetof(FVM_Value, type)));
        bytes.push_back(loose || code[values.first].opcode == PushNull ? FVM_VALUE_NULL : FVM_VALUE_UNDEFINED);
        bytes.push_back(0x0f);
        bytes.push_back(loose ? 0x96 : 0x94); /* setbe / sete al */
        bytes.push_back(0xc0);
    }
    else
    {
        DrawRegisters regs = {};
        size_t cursor = values.first;
        if (!draw_registers(regs, values, code) ||
            !draw_expression(bytes, code, cursor, values.receiver, regs, values, true, true))
        {
            return false;
        }
        if (!(plan.flags & FVM_COMPARE_STORES))
        {
            if (!draw_expression(bytes, code, cursor, values.call, regs, values, false, true))
            {
                return false;
            }
            bool invert;
            compare_sse(bytes, compare_kind(code[values.call].opcode, invert));
        }
        for (size_t i = 0; i < values.stores; ++i)
        {
            draw_store_high(bytes, static_cast<unsigned int>(i), i * sizeof(double));
        }
    }
    if (plan.flags & FVM_COMPARE_STORES)
    {
        const unsigned char success[] = {0xb8, FVM_COMPARE_ADMIT, 0, 0, 0, FVM_JIT_RET};
        append(bytes, success);
        return true;
    }
    const unsigned char flags[] = {
        0x0f, 0xb6, 0xc0,       /* movzx eax,al */
        0xd1, 0xe0,             /* shl eax,1 */
        0x89, 0xc1, 0xd1, 0xe1, /* mov ecx,eax, shl ecx,1 */
        0x09, 0xc8, 0x83, 0xf0  /* or eax,ecx, xor eax,imm8 */
    };
    append(bytes, flags);
    bytes.push_back(FVM_COMPARE_ADMIT | ((plan.flags & FVM_TEST_NOT) ? FVM_COMPARE_FINAL : 0U));
    bytes.push_back(FVM_JIT_RET);
    return true;
}


/* EN: Append one rollback-safe arithmetic or comparison entry.
 * RU: Добавить одно арифметическое выражение или сравнение с откатом при отказе. */
static bool append_scalar(FVM_JitCode &parent, FVM_JitCode *&group, register_x64::Bytes &bytes,
                          const Instruction *code, RegisterCompareLeaf &plan, RegisterDirectSite &site)
{
    plan.exit = static_cast<unsigned int>(site.exit);
    plan.values.entry = static_cast<unsigned int>(bytes.size());
    if (!emit_compare_leaf(bytes, code, plan) || bytes.size() > FVM_JIT_MAX_CODE_BYTES)
    {
        bytes.resize(plan.values.entry);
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
    site.leaf = FVM_COMPARE_LEAF | static_cast<unsigned int>(offset);
    return true;
}


/* EN: Attach a complete comparison to the method's existing leaf buffer.
 * Reject partial expressions, backward edges and tails crossing a poll.
 * RU: Добавить законченное сравнение в буфер метода. Пропустить неполные
 * выражения, обратные рёбра и участки длиннее интервала опроса. */
static bool plan_compare_leaf(FVM_JitCode &parent, FVM_JitCode *&group, register_x64::Bytes &bytes,
                              const Instruction *code, size_t first, size_t length, RegisterDirectSite &site)
{
    RegisterCompareLeaf plan = {};
    plan.values.first = static_cast<unsigned int>(first);
    if (!compare_empty(code, first, length, plan) && !compare_numbers(code, first, length, plan))
    {
        return false;
    }
    const size_t pc = plan.values.call;
    if (plan.flags & FVM_COMPARE_DIRECT)
    {
        if (code[pc].index <= pc || code[pc].index >= length)
        {
            return false;
        }
        const RegisterDirectSite direct = {first, 0, pc + 1, code[pc].index, plan.flags, fvm_pen::None};
        site = direct;
    }
    else
    {
        if (pc + 3 >= length || code[pc + 1].opcode != SetLocal || !test_reload(code, pc + 2) ||
            !test_tail(code, first, pc + 3, length, plan.flags, site))
        {
            return false;
        }
        plan.flags = site.leaf;
    }
    if (site.exit - first > FVM_JIT_POLL_MASK)
    {
        return false;
    }
    return append_scalar(parent, group, bytes, code, plan, site);
}
