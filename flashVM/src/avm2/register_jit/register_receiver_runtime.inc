/* Copyright (c) 2027 bhgv
 * [GC:] EN: Carry a computed property operand through one x64 call-plan entry.
 * RU: Провести вычисленный операнд через один вход плана вызовов x64.
 */


/* EN/RU: See RegisterLoopFrame. / См. RegisterLoopFrame. */
FVM_Result RegisterLoopFrame::invoke_producer(Invocation &state, size_t pc, size_t first, bool span,
                                               FVM_Value *scratch, FVM_Value &result)
{
    const Instruction *const code = state.operations;
    const Instruction &access = code[pc];
    const FVM_Value *const locals = state.activation.locals_.begin();
    const size_t count = invoke_read(access.opcode) ? 0 : access.arguments;
    FVM_Value key;
    if (invoke_late(access.opcode))
    {
        invoke_operand(code[first + 1], locals, key);
    }
    const FVM_Value *args = invoke_arguments(code + pc - count, locals, count, span, scratch);
    return invoke_at(state, pc, locals[code[first].index], key, args, result);
}


/* [GC:] EN/RU: See RegisterLoopFrame. / См. RegisterLoopFrame. */
bool RegisterLoopFrame::evaluate_arguments(Invocation &state, const RegisterCallArguments &arguments,
                                           size_t count, FVM_Value *scratch)
{
    const Instruction *const code = state.operations;
    Activation &activation = state.activation;
    const FVM_Value *const locals = activation.locals_.begin();
    typedef int (*Evaluate)(const FVM_Value *, RegisterDrawOutput *);
    const FVM_JitCode &group = *state.code->blocks.back().code;
    const unsigned char *entry = static_cast<const unsigned char *>(group.memory) + arguments.entry;
    Evaluate evaluate = 0;
    std::memcpy(&evaluate, &entry, sizeof(evaluate));
    RegisterDrawOutput values;
    if (!evaluate(locals, &values))
    {
        return false;
    }
    for (size_t i = 0; i < arguments.stores; ++i)
    {
        FVM_Value value;
        fvm_value_number(&value, values.locals[i]);
        activation.store_local(arguments.targets[i], value);
    }
    for (size_t i = 0; i < count; ++i)
    {
        if (arguments.numeric & (1U << i))
        {
            fvm_value_number(scratch + i, values.arguments[i]);
        }
        else
        {
            invoke_operand(code[arguments.loads[i]], locals, scratch[i]);
        }
    }
    return true;
}


/* EN/RU: See RegisterLoopFrame. / См. RegisterLoopFrame. */
FVM_Result RegisterLoopFrame::invoke_receiver(Invocation &state, unsigned int plan,
                                               const RegisterCallArguments *arguments, const unsigned char *stages)
{
    const size_t producer = plan % FVM_READ_PCS;
    const size_t tail = arguments ? arguments->call : producer + ((plan / FVM_READ_PCS) & FVM_JIT_POLL_MASK);
    const Instruction *const code = state.operations;
    const Instruction &access = code[producer];
    const bool source_key = invoke_late(access.opcode);
    const size_t source_count = invoke_read(access.opcode) ? 0 : access.arguments;
    const size_t first = arguments ? arguments->first : producer - source_count - 1 - source_key;
    const bool rooted_chain = arguments && arguments->stages;
    state.next = first;
    if (!direct_interval(state, tail + 1 - first, rooted_chain))
    {
        return FVM_OK;
    }

    Activation &activation = state.activation;
    const FVM_Value *const locals = activation.locals_.begin();
    FVM_Value argument_values[FVM_INVOKE_SCRATCH], key, receiver;
    FVM_Result status;
    if (rooted_chain)
    {
        RegisterPropertyStage stage;
        const unsigned char *const numeric = stages + arguments->stages * sizeof(stage);
        std::memcpy(&stage, stages, sizeof(stage));
        for (size_t i = 0; i < arguments->stages; ++i)
        {
            if (stage.operands >= FVM_CHAIN_NUMERIC_BASE)
            {
                RegisterCallArguments operands;
                const size_t index = stage.operands - FVM_CHAIN_NUMERIC_BASE;
                std::memcpy(&operands, numeric + index * sizeof(operands), sizeof(operands));
                const Instruction &op = code[stage.call];
                const size_t count = invoke_read(op.opcode) ? 0 : op.arguments;
                if (!evaluate_arguments(state, operands, count, argument_values))
                {
                    return FVM_OK;
                }
                if (invoke_late(op.opcode))
                {
                    invoke_operand(code[operands.target + 1], locals, key);
                }
                status = invoke_at(state, stage.call, locals[code[operands.target].index], key, argument_values, receiver);
            }
            else
            {
                status = invoke_producer(state, stage.call, stage.first, stage.operands == FVM_CHAIN_SPAN,
                    argument_values, receiver);
            }
            if (status != FVM_OK)
            {
                return status;
            }
            if (!direct_interval(state, tail + 1 - state.next, rooted_chain))
            {
                activation.stack_.push_back(receiver);
                return FVM_OK;
            }
            stages += sizeof(stage);
            if (i + 1 < arguments->stages)
            {
                std::memcpy(&stage, stages, sizeof(stage));
            }
            const size_t next = i + 1 < arguments->stages ? stage.first : arguments->resume;
            status = admitted_moves(state, state.next, next - state.next, &receiver);
            if (status != FVM_OK)
            {
                return status;
            }
        }
    }
    else if (producer)
    {
        status = invoke_producer(state, producer, first, (plan & FVM_INVOKE_SOURCE_SPAN) != 0,
            argument_values, receiver);
        if (status != FVM_OK)
        {
            return status;
        }
    }
    const bool stored = producer && code[producer + 1].opcode == SetLocal;
    const bool unrooted = producer && !stored;
    /* [GC:] EN: Keep the original receiver live while guest code consumes it.
     * The owner slot retains any other value, including strings and metadata.
     * Without that slot, keep such values on the original operand path.
     * RU: Удержать получателя на время вызова. Любое другое значение, включая
     * строки и метаданные, удерживает локальный слот либо штатный стек. */
    if (producer && (!direct_interval(state, tail + 1 - state.next) ||
        (unrooted && (receiver.type != FVM_VALUE_OBJECT || !receiver.object || receiver.metatable ||
            receiver.object->owner != state.context))))
    {
        activation.stack_.push_back(receiver);
        return FVM_OK;
    }
    const Instruction &consumer = code[tail];
    const size_t count = invoke_read(consumer.opcode) ? 0 : consumer.arguments;
    const size_t start = tail - count;
    const bool key_load = invoke_late(consumer.opcode);
    const size_t target = arguments ? arguments->target : start - key_load - stored;
    if (stored)
    {
        status = admitted_moves(state, producer + 1, target - (producer + 1), &receiver);
        if (status != FVM_OK)
        {
            return status;
        }
    }
    FVM_ObjectRootScope root(unrooted ? state.context : 0, unrooted ? receiver.object : 0);

    const FVM_Value *args = argument_values;
    if (arguments && (arguments->numeric || arguments->stores))
    {
        if (!evaluate_arguments(state, *arguments, count, argument_values))
        {
            if (unrooted)
            {
                activation.stack_.push_back(receiver);
            }
            return FVM_OK;
        }
    }
    else
    {
        args = invoke_arguments(code + start, locals, count, (plan & FVM_INVOKE_SPAN) != 0, argument_values);
    }
    if (key_load)
    {
        const size_t key_pc = arguments ? target + !unrooted : start - 1;
        invoke_operand(code[key_pc], locals, key);
    }
    ++state.context->execution_mode.stats.native_entries;
    ++state.context->execution_mode.abc_register_regions;
    FVM_Value result;
    status = invoke_at(state, tail, unrooted ? receiver : locals[code[target].index], key, args, result);
    if (status != FVM_OK || invoke_discards(consumer.opcode))
    {
        return status;
    }
    const Instruction &sink = code[tail + 1];
    const size_t length = activation.method_.length;
    const size_t returned = call_return_pc(code, tail + 1, length);
    if (returned && admit_invoke_return(state, returned, activation.method_.result, result))
    {
        return invoke_return(state, returned, result);
    }
    if (tail + 2 < length && (sink.opcode == SetLocal || sink.opcode == Pop) && direct_interval(state, 1))
    {
        status = invoke_charge(state, tail + 1, activation.script_.work);
        if (status == FVM_OK && sink.opcode == SetLocal)
        {
            activation.store_local(sink.index, result);
        }
        return status;
    }
    activation.stack_.push_back(result);
    return FVM_OK;
}


/* EN/RU: See register_direct.hpp. / См. register_direct.hpp. */
FVM_Result enter_register_receiver(FVM_JitInvocation *frame, unsigned int plan)
{
    return RegisterLoopFrame::invoke_receiver(*static_cast<Invocation *>(frame), plan);
}


/* EN/RU: See register_direct.hpp. / См. register_direct.hpp. */
FVM_Result enter_register_arguments(FVM_JitInvocation *frame, unsigned int descriptor)
{
    const FVM_JitCode &group = *frame->code->blocks.back().code;
    const unsigned char *record = group.source.begin() + descriptor;
    RegisterCallArguments arguments;
    std::memcpy(&arguments, record, sizeof(arguments));
    return RegisterLoopFrame::invoke_receiver(*static_cast<Invocation *>(frame), arguments.producer, &arguments,
        record + sizeof(arguments));
}
