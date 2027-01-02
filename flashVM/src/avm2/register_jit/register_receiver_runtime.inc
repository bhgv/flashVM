/* Copyright (c) 2027 bhgv
 * [GC:] EN: Carry a computed property operand through one x64 call-plan entry.
 * RU: Провести вычисленный операнд через один вход плана вызовов x64.
 */


/* EN/RU: See RegisterLoopFrame. / См. RegisterLoopFrame. */
FVM_Result RegisterLoopFrame::invoke_receiver(Invocation &state, unsigned int plan,
                                               const RegisterCallArguments *arguments)
{
    const size_t producer = plan % FVM_READ_PCS;
    const size_t tail = arguments ? arguments->call : producer + ((plan / FVM_READ_PCS) & FVM_JIT_POLL_MASK);
    const Instruction *const code = state.operations;
    const Instruction &access = code[producer];
    const bool source_key = invoke_late(access.opcode);
    const size_t source_count = invoke_read(access.opcode) ? 0 : access.arguments;
    const size_t first = arguments ? arguments->first : producer - source_count - 1 - source_key;
    state.next = first;
    if (!direct_interval(state, tail + 1 - first))
    {
        return FVM_OK;
    }

    Activation &activation = state.activation;
    const FVM_Value *const locals = activation.locals_.begin();
    FVM_Value argument_values[FVM_INVOKE_SCRATCH], key, receiver;
    FVM_Result status;
    if (producer)
    {
        if (source_key)
        {
            invoke_operand(code[first + 1], locals, key);
        }
        const FVM_Value *args = invoke_arguments(code + producer - source_count, locals, source_count,
            (plan & FVM_INVOKE_SOURCE_SPAN) != 0, argument_values);
        status = invoke_at(state, producer, locals[code[first].index], key, args, receiver);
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
    if (arguments)
    {
        typedef int (*Evaluate)(const FVM_Value *, double *);
        const FVM_JitCode &group = *state.code->blocks.back().code;
        const unsigned char *entry = static_cast<const unsigned char *>(group.memory) + arguments->entry;
        Evaluate evaluate = 0;
        std::memcpy(&evaluate, &entry, sizeof(evaluate));
        double values[FVM_INVOKE_SCRATCH];
        if (!evaluate(locals, values))
        {
            /* [GC:] EN: Resume after the producer or after the stores already
             * committed above. The leaf made no guest-visible changes.
             * RU: Продолжить после источника или уже выполненных записей.
             * Машинная функция не меняла видимое скрипту состояние. */
            if (unrooted)
            {
                activation.stack_.push_back(receiver);
            }
            return FVM_OK;
        }
        for (size_t i = 0; i < count; ++i)
        {
            if (arguments->numeric & (1U << i))
            {
                fvm_value_number(argument_values + i, values[i]);
            }
            else
            {
                invoke_operand(code[arguments->loads[i]], locals, argument_values[i]);
            }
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
    RegisterCallArguments arguments;
    std::memcpy(&arguments, group.source.begin() + descriptor, sizeof(arguments));
    return RegisterLoopFrame::invoke_receiver(*static_cast<Invocation *>(frame), arguments.producer, &arguments);
}
