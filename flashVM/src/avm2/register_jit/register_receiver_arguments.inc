/* Copyright (c) 2027 bhgv
 * EN: Encode call operands and emit their guarded scalar computations on x64.
 * RU: Кодировать операнды вызовов и генерировать их проверяемые вычисления на x64.
 */


/* EN: Append the descriptor and optional stage records to the shared mapping.
 * Numeric records follow the stages and are indexed from their operand field.
 * RU: Добавить описание и записи источников в общий буфер метода. Числовые
 * записи следуют за источниками и адресуются из поля операндов. */
static void save_call_arguments(FVM_JitCode &parent, FVM_JitCode *&group, RegisterDirectSite &site,
                                RegisterCallArguments &plan, const RegisterPropertyStage *stages = 0,
                                const RegisterCallArguments *numeric = 0, size_t count = 0)
{
    if (!group)
    {
        parent.blocks.push_back(FVM_JitBlock(0, site.first));
        group = new FVM_JitCode;
        parent.blocks.back().code = group;
    }
    plan.first = static_cast<unsigned int>(site.first);
    plan.call = static_cast<unsigned int>(site.call);
    const size_t offset = group->source.size();
    const size_t stage_bytes = plan.stages * sizeof(RegisterPropertyStage);
    const size_t numeric_bytes = count * sizeof(RegisterCallArguments);
    group->source.resize(offset + sizeof(plan) + stage_bytes + numeric_bytes);
    unsigned char *const record = group->source.begin() + offset;
    std::memcpy(record, &plan, sizeof(plan));
    if (stage_bytes)
    {
        std::memcpy(record + sizeof(plan), stages, stage_bytes);
    }
    if (numeric_bytes)
    {
        std::memcpy(record + sizeof(plan) + stage_bytes, numeric, numeric_bytes);
    }
    site.arguments = static_cast<unsigned int>(offset + 1);
}


/* EN: Emit pure argument expressions in their original order into an SSE2
 * suffix beginning at first. Roll back emitted bytes on refusal. The active
 * frame owns the inputs until all runtime guards have passed.
 * RU: Вычислять аргументы SSE2 в исходном порядке, начиная с first. При
 * отказе удалить добавленные байты. До прохождения проверок входы удерживает кадр. */
static bool emit_call_arguments(register_x64::Bytes &bytes, const Instruction *code, size_t first,
                                RegisterCallArguments &plan)
{
    using namespace register_x64;
    const size_t at = bytes.size();
    const unsigned char entry[] = {FVM_JIT_ENDBR_0, FVM_JIT_ENDBR_1, FVM_JIT_ENDBR_2, FVM_JIT_ENDBR_3};
    const unsigned char store[] = {0xf2, 0x0f, 0x11, 0x46}; /* movsd [rsi+disp8],xmm0 */
    const unsigned char done[] = {0xb8, 1, 0, 0, 0, FVM_JIT_RET}; /* mov eax,1; ret */
    append(bytes, entry);
    RegisterDrawLeaf values = {};
    DrawRegisters regs = {};
    if (!plan.producer && first < plan.target)
    {
        values.first = static_cast<unsigned int>(first);
        values.receiver = plan.target;
        values.call = plan.call;
        size_t cursor = first;
        if (!draw_registers(regs, values, code) ||
            !draw_expression(bytes, code, cursor, plan.target, regs, values, true, false, 0, true))
        {
            bytes.resize(at);
            return false;
        }
    }
    const Instruction &consumer = code[plan.call];
    const size_t count = consumer.opcode == GetProperty || consumer.opcode == GetPublicLate ? 0 : consumer.arguments;
    for (size_t i = 0; i < count; ++i)
    {
        if (plan.numeric & (1U << i))
        {
            size_t cursor = plan.loads[i];
            const size_t end = i + 1 < count ? plan.loads[i + 1] : plan.call;
            if (!draw_expression(bytes, code, cursor, end, regs, values, false, false, 0, true))
            {
                bytes.resize(at);
                return false;
            }
            append(bytes, store);
            bytes.push_back(static_cast<unsigned char>(i * sizeof(double)));
        }
    }
    for (unsigned int i = 0; i < values.stores; ++i)
    {
        plan.targets[i] = values.targets[i];
        draw_store_high(bytes, i, offsetof(RegisterDrawOutput, locals) + i * sizeof(double));
    }
    plan.stores = values.stores;
    append(bytes, done);
    if (bytes.size() > FVM_JIT_MAX_CODE_BYTES)
    {
        bytes.resize(at);
        return false;
    }
    plan.entry = static_cast<unsigned int>(at);
    return true;
}


/* EN: Attach the guarded leaf for a standalone site to its owning method.
 * RU: Присоединить проверяемую функцию отдельного участка к его методу. */
static bool record_call_arguments(FVM_JitCode &parent, FVM_JitCode *&group, register_x64::Bytes &bytes,
                                  const Instruction *code, RegisterDirectSite &site, RegisterCallArguments &plan)
{
    plan.call = static_cast<unsigned int>(site.call);
    if (!emit_call_arguments(bytes, code, site.first, plan))
    {
        return false;
    }
    save_call_arguments(parent, group, site, plan);
    return true;
}
