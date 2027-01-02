/* Copyright (c) 2027 bhgv
 * [GC:] EN: Pass live receivers and keys to shared property implementations.
 * RU: Передавать удерживаемые получатель и ключ общей реализации свойств.
 */


/* EN/RU: See RegisterLoopFrame. / См. RegisterLoopFrame. */
FVM_Result RegisterLoopFrame::read(Invocation &state, size_t first, unsigned int flags)
{
    state.next = first;
    const Instruction *code = state.operations + first;
    const bool indexed = code[1].opcode == GetLocal;
    const size_t loads = indexed ? 3 : 2;
    const bool test = (flags & FVM_READ_BRANCH) != 0;
    const unsigned int tail = flags / FVM_READ_PCS;
    const bool invert = test && (tail & FVM_TEST_NOT);
    const bool convert = test && (tail & (FVM_TEST_NOT | FVM_TEST_BOOLEAN));
    const bool copy = test ? (tail & FVM_TEST_COPY) != 0 : (flags & FVM_READ_COPY) != 0;
    const size_t stores = 1 + (test ? 2 : 0) + (convert ? 3 : 0) + (copy ? 2 : 0);
    if (!direct_interval(state, loads + stores))
    {
        return FVM_OK;
    }
    Activation &activation = state.activation;
    const Instruction &access = code[loads - 1];
    if (state.diagnostic)
    {
        state.diagnostic->locate(access);
    }
    state.next += loads;
    state.steps += loads;
    FVM_Result status = activation.script_.work.step(loads);
    if (status != FVM_OK)
    {
        return status;
    }
    state.context->gc_background.frame = 0;
    const FVM_Value &receiver = activation.locals_[code[0].index];
    FVM_Value value;
    status = indexed ?
        activation.public_property(access, receiver, activation.locals_[code[1].index], 0, value) :
        activation.read_property(receiver, activation.script_.movie.properties[access.index], value);
    if (status != FVM_OK)
    {
        return status;
    }
    /* [GC:] EN: Guest code may have run. Materialize the stack only on exit
     * to the original store. No callback can separate the successful stores.
     * RU: После геттера восстановить стек только для выхода к штатной записи.
     * Между успешными записями нет обратных вызовов. */
    FVM_Value decision;
    if (test)
    {
        decision = value;
    }
    if (!direct_interval(state, stores) || (test && (decision.metatable ||
        (decision.type != FVM_VALUE_BOOLEAN && coerce(state.context, decision, BooleanType) != FVM_OK))))
    {
        activation.stack_.push_back(value);
        return FVM_OK;
    }
    if (state.diagnostic)
    {
        state.diagnostic->locate(code[loads + stores - 1]);
    }
    status = activation.script_.work.step(stores);
    if (status == FVM_OK)
    {
        activation.store_local(code[loads].index, value);
        size_t cursor = loads + 2;
        if (convert)
        {
            if (invert)
            {
                fvm_value_boolean(&decision, !decision.boolean);
            }
            activation.store_local(code[cursor + 1].index, decision);
            cursor += 3;
        }
        if (copy)
        {
            activation.store_local(code[cursor].index, convert ? decision : value);
        }
        state.steps += stores;
        state.next += stores;
        if (test)
        {
            const Instruction &branch = code[loads + stores - 1];
            state.condition = (decision.boolean != 0) == (branch.opcode == IfTrue);
            if (state.condition)
            {
                state.next = branch.index;
            }
        }
    }
    return status;
}


/* [GC:] EN/RU: See RegisterLoopFrame. / См. RegisterLoopFrame. */
FVM_Result RegisterLoopFrame::read_index_equal(Invocation &state, size_t first)
{
    state.next = first;
    const Instruction *const code = state.operations + first;
    const size_t loads = 3;
    const bool alias = code[loads + 2].opcode == SetLocal;
    const size_t compare = loads + (alias ? 3 : 1);
    const size_t end = compare + 4;
    const bool full = direct_interval(state, end);
    if (!full && !direct_interval(state, loads + 1))
    {
        return FVM_OK;
    }

    Activation &activation = state.activation;
    FVM_Context *const context = state.context;
    const FVM_Value &receiver = activation.locals_[code[0].index];
    const FVM_Value &key = activation.locals_[code[1].index];
    unsigned long index;
    const FVM_Value *cell = 0;
    if (array_number_index(context, receiver, key, index))
    {
        cell = array_own_cell(*receiver.object, index);
    }

    FVM_Value value;
    size_t charged = 0;
    bool complete = full;
    if (cell)
    {
        value = *cell;
    }
    else
    {
        if (state.diagnostic)
        {
            state.diagnostic->locate(code[loads - 1]);
        }
        state.next += loads;
        state.steps += loads;
        FVM_Result status = activation.script_.work.step(loads);
        if (status != FVM_OK)
        {
            return status;
        }
        charged = loads;
        context->gc_background.frame = 0;
        status = activation.public_property(code[loads - 1], receiver, key, 0, value);
        if (status != FVM_OK)
        {
            return status;
        }
        complete = full && direct_interval(state, end - charged);
        if (!complete && !direct_interval(state, 1))
        {
            activation.stack_.push_back(value);
            return FVM_OK;
        }
    }

    const size_t dest = code[loads].index;
    FVM_Value right, result;
    bool equal = false;
    if (complete)
    {
        const size_t source = code[alias ? loads + 1 : compare + 1].index;
        right = source == dest ? value : activation.locals_[source];
        const Opcode opcode = code[compare + 2].opcode;
        if (value.type == FVM_VALUE_NUMBER && right.type == FVM_VALUE_NUMBER && !value.metatable && !right.metatable)
        {
            fvm_value_boolean(&result, value.number == right.number);
            equal = true;
        }
        else
        {
            equal = pure_test(context, opcode, value, right) &&
                activation.scalar_pair(opcode, value, right, result) == FVM_OK;
        }
    }
    const size_t next = equal ? end : loads + 1;
    if (state.diagnostic)
    {
        state.diagnostic->locate(code[next - 1]);
    }
    const FVM_Result status = activation.script_.work.step(next - charged);
    if (status != FVM_OK)
    {
        return status;
    }
    activation.store_local(dest, value);
    if (equal)
    {
        if (alias)
        {
            activation.store_local(code[loads + 2].index, right);
        }
        activation.store_local(code[compare + 3].index, result);
    }
    state.steps += next - charged;
    state.next = first + next;
    return FVM_OK;
}


/* EN/RU: See register_direct.hpp. / См. register_direct.hpp. */
FVM_Result enter_register_read(FVM_JitInvocation *frame, unsigned int plan)
{
    Invocation &state = *static_cast<Invocation *>(frame);
    const unsigned int first = plan % FVM_READ_PCS;
    if (plan & FVM_READ_TYPED)
    {
        return RegisterLoopFrame::copy_typed(state, first);
    }
    return plan & FVM_READ_EQUAL ? RegisterLoopFrame::read_index_equal(state, first) :
        RegisterLoopFrame::read(state, first, plan & ~(FVM_READ_PCS - 1U));
}


/* [GC:] EN: Test whether coercion of this value is callback-free. Class and
 * reference checks only inspect the existing type and may reject the guard.
 * RU: Проверить, выполняется ли приведение без обратных вызовов. Проверки
 * классов и ссылок читают существующий тип и могут отклонить вход. */
static bool direct_coercion(Type type, const FVM_Value &value)
{
    if (value.metatable)
    {
        return false;
    }
    switch (type)
    {
    case NumberType: case IntType: case UIntType:
        return value.type == FVM_VALUE_NUMBER;
    case BooleanType:
        return value.type == FVM_VALUE_BOOLEAN;
    case StringType:
        return value.type == FVM_VALUE_STRING || value.type == FVM_VALUE_NULL || value.type == FVM_VALUE_UNDEFINED;
    default:
        return true;
    }
}


/* EN/RU: See RegisterLoopFrame. / См. RegisterLoopFrame. */
FVM_Result RegisterLoopFrame::typed_store(Invocation &state, size_t cast, FVM_Value value, bool load)
{
    const size_t work = load ? 3 : 2;
    const Instruction &conversion = state.operations[cast];
    const Type type = static_cast<Type>(conversion.index);
    Activation &activation = state.activation;
    if (!direct_interval(state, work) || !direct_coercion(type, value) ||
        coerce_linked(activation.script_.movie, value, type, conversion.arguments) != FVM_OK)
    {
        return FVM_OK;
    }
    const FVM_Result status = activation.script_.work.step(work);
    if (status != FVM_OK)
    {
        return status;
    }
    const Instruction &store = state.operations[cast + 1];
    if (state.diagnostic)
    {
        state.diagnostic->locate(store);
    }
    activation.store_local(store.index, value);
    state.steps += work;
    state.next = cast + 2;
    ++state.context->execution_mode.stats.native_entries;
    ++state.context->execution_mode.abc_register_regions;
    return FVM_OK;
}


/* EN/RU: See RegisterLoopFrame. / См. RegisterLoopFrame. */
FVM_Result RegisterLoopFrame::copy_typed(Invocation &state, size_t first)
{
    state.next = first;
    return typed_store(state, first + 1, state.activation.locals_[state.operations[first].index], true);
}
