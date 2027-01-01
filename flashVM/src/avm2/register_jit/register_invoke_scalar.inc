/* Copyright (c) 2027 bhgv
 * EN: Inline an exact, effect-free callstatic expression into its x64 consumer.
 * RU: Встроить точное выражение callstatic без побочных эффектов в потребителя x64.
 */


/* EN: Substitute actual loads into a verified expression. No receiver reads,
 * user conversion, branches, hidden arguments, handlers or captured scopes.
 * The machine result remains in XMM0 for the next expression.
 * RU: Подставить аргументы в проверенное выражение. Исключить чтение this,
 * пользовательские преобразования, переходы, скрытые параметры, обработчики
 * и захваченные области. Результат оставить в XMM0 для следующего выражения. */
static bool emit_inline_result(const FVM_AVM2Movie &movie, const Instruction *code, size_t pc,
                               register_x64::Bytes &bytes)
{
    const Instruction &op = code[pc];
    if (op.opcode != CallStatic)
    {
        return false;
    }
    const Method &method = movie.methods[op.index];
    if (method.klass != FVM_AVM2_NO_CLASS || method.outer || method.outer_required || method.arguments_object ||
        method.rest || method.sets_dxns || method.handler_count || method.parameter_count != op.arguments ||
        (method.result != NumberType && method.result != AnyType) || method.length < 2 ||
        method.length > FVM_JIT_POLL_MASK)
    {
        return false;
    }
    const Instruction *body = movie.instructions.begin() + method.first;
    const Instruction *args = code + pc - op.arguments;
    if (body[method.length - 1].opcode != ReturnValue)
    {
        return false;
    }
    const size_t start = body[0].opcode == GetLocal && !body[0].index && body[1].opcode == PushScope ? 2 : 0;
    fvm_detail::vector<Instruction> expression;
    for (size_t i = start; i + 1 < method.length; ++i)
    {
        const Instruction &ins = body[i];
        const Opcode kind = ins.opcode;
        if (kind == GetLocal)
        {
            if (!ins.index || ins.index > op.arguments)
            {
                return false;
            }
            const Instruction &actual = args[ins.index - 1];
            if (actual.opcode != GetLocal && !number_literal(actual.opcode))
            {
                return false;
            }
            expression.push_back(actual);
        }
        else if (number_literal(kind) || kind == Add || kind == Subtract || kind == Multiply || kind == Divide ||
                 kind == Negate || kind == Increment || kind == Decrement || (kind == Coerce && ins.index == NumberType))
        {
            expression.push_back(ins);
        }
        else
        {
            return false;
        }
    }
    /* EN: A typed but unused argument must still pass its conversion guard.
     * RU: Проверить преобразование даже неиспользуемого типизированного параметра. */
    for (size_t i = 0; i < op.arguments; ++i)
    {
        const Type type = movie.parameters[method.parameters + i].type;
        if (type != AnyType && (type != NumberType ||
            (args[i].opcode != GetLocal && !number_literal(args[i].opcode)) || !draw_load(bytes, args[i], 0, 0)))
        {
            return false;
        }
    }
    DrawRegisters regs = {};
    RegisterDrawLeaf values = {};
    size_t cursor = 0;
    return draw_expression(bytes, expression.begin(), cursor, expression.size(), regs, values, false, false, 0, true);
}


/* EN: Keep the method and consumer in one leaf. Roll back emitted guards if
 * the ordinary dispatch is needed. The caller retains all original labels.
 * RU: Объединить метод и потребителя. При необходимости обычного вызова
 * отменить генерацию проверок. Все исходные метки остаются у вызывающего. */
static bool try_inline_result(const FVM_AVM2Movie &movie, const Instruction *code, size_t pc,
                              register_x64::Bytes &bytes)
{
    const size_t before = bytes.size();
    if (emit_inline_result(movie, code, pc, bytes) && bytes.size() <= FVM_JIT_MAX_CODE_BYTES)
    {
        return true;
    }
    bytes.resize(before);
    return false;
}


#include "register_invoke_bounded.inc"


/* [GC:] EN: Store a pointer-free record in the method's existing group.
 * RU: Записать описание без указателей в общую группу текущего метода. */
static void record_invoke(FVM_JitCode &parent, FVM_JitCode *&group, RegisterInvokeDraw plan, RegisterDirectSite &site,
                          const RegisterInvokeNumeric &numeric, const fvm_detail::vector<RegisterHome> &homes,
                          const RegisterCall *calls = 0)
{
    if (!group)
    {
        parent.blocks.push_back(FVM_JitBlock(0, plan.first));
        group = new FVM_JitCode;
        parent.blocks.back().code = group;
    }
    if (numeric.words)
    {
        const size_t at = group->source.size();
        const size_t length = homes.size() * sizeof(RegisterHome);
        group->source.resize(at + sizeof(numeric) + length + numeric.calls * sizeof(RegisterCall));
        unsigned char *const record = group->source.begin() + at;
        std::memcpy(record, &numeric, sizeof(numeric));
        std::memcpy(record + sizeof(numeric), homes.begin(), length);
        if (numeric.calls)
        {
            std::memcpy(record + sizeof(numeric) + length, calls, numeric.calls * sizeof(RegisterCall));
        }
        plan.numeric = static_cast<unsigned int>(at + 1);
    }
    const size_t offset = group->source.size();
    group->source.resize(offset + sizeof(plan));
    std::memcpy(group->source.begin() + offset, &plan, sizeof(plan));
    site.leaf = FVM_INVOKE_LOCAL | FVM_INVOKE_PLAN | static_cast<unsigned int>(offset);
}


/* EN: Keep a numeric method result unboxed until it reaches its store or test.
 * RU: Сохранить результат метода числом до записи либо проверки условия. */
static void plan_inline_result(const FVM_AVM2Movie &movie, const Method &method, FVM_JitCode &parent,
                               FVM_JitCode *&group, register_x64::Bytes &bytes, const Instruction *code,
                               RegisterDirectSite &site, size_t &scan_left)
{
    using namespace register_x64;
    const unsigned char entry[] = {FVM_JIT_ENDBR_0, FVM_JIT_ENDBR_1, FVM_JIT_ENDBR_2, FVM_JIT_ENDBR_3};
    const unsigned char done[] = {0xf2, 0x0f, 0x11, 0x06, 0xb8, 1, 0, 0, 0, FVM_JIT_RET}; /* movsd [rsi],xmm0 */
    const size_t start = bytes.size();
    append(bytes, entry);
    RegisterInvokeNumeric numeric = {};
    fvm_detail::vector<RegisterHome> homes;
    if (try_inline_result(movie, code, site.call, bytes) && bytes.size() + sizeof(done) <= FVM_JIT_MAX_CODE_BYTES)
    {
        append(bytes, done);
    }
    else
    {
        bytes.resize(start);
        if (!try_bounded_call(movie, method, code, site.call, bytes, scan_left, numeric, homes))
        {
            return;
        }
    }
    const RegisterInvokeDraw plan = {static_cast<unsigned int>(site.first), static_cast<unsigned int>(site.call),
        0, static_cast<unsigned int>(start), 0, false, false, true, 0, false};
    site.branch = site.leaf & FVM_INVOKE_TEST ? code[site.call + 1].index : 0;
    record_invoke(parent, group, plan, site, numeric, homes);
}
