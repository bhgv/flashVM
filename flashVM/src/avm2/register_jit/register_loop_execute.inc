/* Copyright (c) 2027 bhgv
 * EN: Transfer live state around one native register passage.
 * RU: Переносить живое состояние при входе и выходе машинного участка.
 */

/* [GC:] EN: Copy a checked scalar or a temporary alias into one transfer cell.
 * A pointer into object storage is valid only for this native passage.
 * RU: Скопировать проверенное число либо временный адрес в ячейку переноса.
 * Указатель на слот объекта пригоден только на текущем машинном проходе. */
template <class Cell>
bool capture_register_cell(Cell &cell, const RegisterHome &home, const FVM_Value &value)
{
    if (home.source == DirectFieldSource)
    {
        const FVM_Value *field = &value;
        if (sizeof(Cell) != sizeof(field))
        {
            return false;
        }
        std::memcpy(&cell, &field, sizeof(field));
        return true;
    }
    if (home.word)
    {
        int32_t input;
        if (!register_word(value, input))
        {
            return false;
        }
        std::memcpy(&cell, &input, sizeof(input));
        return true;
    }
    return capture_number(value, cell);
}


/* EN/RU: See RegisterLoopFrame. / См. RegisterLoopFrame. */
template <class Cell>
bool RegisterLoopFrame::capture(Invocation &state, const FVM_JitCode &child, const RegisterLoopHeader &header,
                               Cell *words, const RegisterBoundField *fields, bool refresh)
{
    const FVM_GCValueBuffer &locals = state.activation.locals_;
    FVM_GCValueBuffer &stack = state.activation.stack_;
    const unsigned char *const homes = child.source.begin() + sizeof(header);
    if (header.math && (stack.empty() || !intrinsic_receiver(state.context, stack.back()) ||
        builtin_class_id(state.context, stack.back()) != NativeMath))
    {
        return false;
    }
    for (size_t i = 0; i < header.homes; ++i)
    {
        RegisterHome home;
        std::memcpy(&home, homes + i * sizeof(home), sizeof(home));
        if (refresh && home.source != FieldSource && home.source != DirectFieldSource &&
            home.source != DenseKeySource && home.source != MovingKeySource && home.source != StoreKeySource)
        {
            continue;
        }
        words[i + 1] = 0;
        if (home.source == InlineSource || (!home.read_before_write && home.source != DirectFieldSource))
        {
            continue;
        }
        if (home.source == DenseKeySource)
        {
            const FVM_Value &receiver = locals[home.slot];
            VectorValue *vector = vector_value(state.context, receiver);
            if (!vector || vector->type != VectorNumberType || receiver.metatable || receiver.object->metatable ||
                sizeof(Cell) != sizeof(FVM_Value *) || sizeof(Cell) != sizeof(size_t))
            {
                return false;
            }
            const FVM_Value *base = vector->elements.begin();
            const size_t count = vector->elements.size();
            std::memcpy(words + i + 1, &base, sizeof(base));
            std::memcpy(words + i + 2, &count, sizeof(count));
            ++i; /* DenseSizeSource is paired with this pointer. */
            continue;
        }
        if (home.source == MovingKeySource || home.source == StoreKeySource)
        {
            const FVM_Value &receiver = locals[home.slot];
            if (sizeof(Cell) != sizeof(receiver.object) ||
                (!numeric_sequence(state.context, receiver) &&
                 (home.source == StoreKeySource || !dictionary_value(state.context, receiver) ||
                  receiver.metatable || receiver.object->metatable || !DictionaryIndex::get(*receiver.object, true))))
            {
                return false;
            }
            std::memcpy(words + i + 1, &receiver.object, sizeof(receiver.object));
            continue;
        }
        if (home.source == FixedKeySource)
        {
            const Instruction *read = state.operations + home.slot;
            const FVM_Value &receiver = locals[read[0].index];
            const FVM_Value &key = read[1].opcode == GetLocal ? locals[read[1].index] : read[1].literal;
            if (numeric_sequence(state.context, receiver) && key.type == FVM_VALUE_NUMBER && !key.metatable)
            {
                const double *number = sequence_read(receiver.object, key.number);
                if (!number || sizeof(Cell) != sizeof(*number))
                {
                    return false;
                }
                std::memcpy(words + i + 1, number, sizeof(*number));
            }
            else
            {
                FVM_Value result;
                bool present = false;
                if (!dictionary_value(state.context, receiver) || receiver.metatable || receiver.object->metatable ||
                    dictionary_read(*receiver.object, key, result, present) != FVM_OK || !present ||
                    !capture_number(result, words[i + 1]))
                {
                    return false;
                }
            }
            continue;
        }
        const bool field = home.source == FieldSource || home.source == DirectFieldSource;
        const FVM_Value &value = field ? *fields[home.slot].value : locals[home.slot];
        if (home.source == LengthSource)
        {
            size_t bytes, units;
            if (!capture_text(state.context, value, bytes, units))
            {
                return false;
            }
            words[i + 1] = static_cast<Cell>(units);
        }
        else if (!capture_register_cell(words[i + 1], home, value))
        {
            return false;
        }
    }

    return true;
}

/* EN/RU: See RegisterLoopFrame. / См. RegisterLoopFrame. */
template <class Cell>
void RegisterLoopFrame::execute(Invocation &state, const FVM_JitCode &child, const RegisterLoopHeader &header,
                                Cell *words, const RegisterBoundField *fields, const RegisterTextView *texts,
                                unsigned long budget, unsigned long text_work, size_t admission)
{
    const FVM_GCValueBuffer &locals = state.activation.locals_;
    FVM_GCValueBuffer &stack = state.activation.stack_;
    const unsigned char *const homes = child.source.begin() + sizeof(header);
    typename RegisterLeaf<Cell>::Entry leaf;
    std::memcpy(&leaf, &child.memory, sizeof(leaf));
    words[0] = RegisterLeafSuspend;
    const unsigned long left = leaf(words, budget, texts, admission);
    if (left == budget)
    {
        /* EN: First-key rejection leaves every local and work counter untouched.
         * RU: Отказ на первом ключе сохраняет все локальные слоты и счётчики работы. */
        return;
    }
    const unsigned long consumed = budget - left;
    unsigned long inline_work = 0;
    if (header.inline_work)
    {
        if (header.branching)
        {
            std::memcpy(&inline_work, words + header.words - sizeof(inline_work) / sizeof(*words), sizeof(inline_work));
        }
        else
        {
            inline_work = consumed * header.inline_work;
        }
    }
    /* [GC:] EN: Pure forward execution has changed only scratch cells. If a
     * call ran, validate its dispatch before publishing locals or work.
     * RU: Прямой числовой участок изменил только временные ячейки. Если был
     * вызов, проверить привязку до публикации локальных и учёта работы. */
    if (inline_work && header.deferred_calls &&
        !bind_register_members(state.activation.script_, locals.begin(), homes, header, 0))
    {
        return;
    }
    FVM_ExecutionModeState &mode = state.context->execution_mode;
    ++mode.stats.native_entries;
    mode.abc_register_regions += header.once;
    uint32_t outcome;
    std::memcpy(&outcome, words, sizeof(outcome));
    if (header.math && outcome == RegisterLeafComplete)
    {
        stack.pop_back();
    }
    const bool returned = header.returns && outcome == RegisterLeafComplete;
    /* EN: A final return discards the frame but still commits its field effects.
     * RU: При возврате кадр исчезает, но выполненные записи полей остаются. */
    const size_t writebacks = header.returns && (!header.sliced || (returned && !header.fields)) ? 0 : header.homes;
    for (size_t i = 0; i < writebacks; ++i)
    {
        RegisterHome home;
        std::memcpy(&home, homes + i * sizeof(home), sizeof(home));
        if ((header.sliced && home.slot == NoRegisterValue) || (returned && home.source != FieldSource))
        {
            continue;
        }
        if (home.written && home.source != DirectFieldSource && home.source != InlineSource)
        {
            if (home.source == IndexAliasSource)
            {
                /* [GC:] EN: A nonzero ordinal identifies the parameter whose
                 * rooted value was copied. Never expose the ordinal to ABC.
                 * RU: Ненулевой номер указывает параметр, чью удерживаемую
                 * ссылку скопировали. Сам номер в ABC не передавать. */
                const size_t root = static_cast<size_t>(words[i + 1]);
                if (root)
                {
                    state.activation.store_local(home.slot, locals[root]);
                    words[i + 1] = 0;
                }
                continue;
            }
            const bool sliced_store = header.sliced && (home.source == FieldSource || home.source == ReceiverSource);
            if (sliced_store || home.source == TrueLocalSource || home.source == FalseLocalSource)
            {
                unsigned int cell;
                unsigned char predicate;
                std::memcpy(&cell, child.source.begin() + header.write_guards + i * sizeof(cell), sizeof(cell));
                std::memcpy(&predicate, words + cell, sizeof(predicate));
                const RegisterBoolean required = home.source == FalseLocalSource ? RegisterBooleanFalse : RegisterBooleanTrue;
                if (predicate != required)
                {
                    continue;
                }
                if (sliced_store)
                {
                    /* EN: A later passage can skip this store after a host mutation.
                     * RU: После изменения хостом следующий проход может обойти запись. */
                    words[cell] = 0;
                }
            }
            if (home.source == ReceiverSource)
            {
                /* [GC:] EN: Materialize just the executed copy through the rooted-local setter.
                 * RU: Опубликовать только исполненную копию через учёт корней локального слота. */
                int32_t ordinal;
                std::memcpy(&ordinal, words + i + 1, sizeof(ordinal));
                state.activation.store_local(home.slot, locals[ordinal - 1]);
                continue;
            }
            FVM_Value value;
            if (home.source == BooleanSource)
            {
                unsigned char predicate;
                std::memcpy(&predicate, words + i + 1, sizeof(predicate));
                if (predicate == RegisterBooleanUnwritten)
                {
                    continue;
                }
                fvm_value_boolean(&value, predicate == RegisterBooleanTrue);
            }
            else if (home.word)
            {
                int32_t output;
                std::memcpy(&output, words + i + 1, sizeof(output));
                fvm_value_number(&value, output);
            }
            else
            {
                fvm_value_number(&value, static_cast<double>(words[i + 1]));
            }
            if (home.slot == NoRegisterValue)
            {
                stack.push_back(value);
            }
            else if (home.source == FieldSource)
            {
                *fields[home.slot].value = value;
            }
            else
            {
                state.activation.store_local(home.slot, value);
            }
        }
    }
    const unsigned long work = header.branching ? consumed : consumed * (header.maximum_work.fixed + text_work);
    state.context->avm1_steps += work;
    state.steps += work - inline_work - consumed * text_work;
    if (returned)
    {
        if (header.return_cell)
        {
            RegisterHome output;
            std::memcpy(&output, homes + (header.return_cell - 1) * sizeof(output), sizeof(output));
            if (output.word)
            {
                int32_t result;
                std::memcpy(&result, words + header.return_cell, sizeof(result));
                fvm_value_number(&state.result, result);
            }
            else
            {
                fvm_value_number(&state.result, static_cast<double>(words[header.return_cell]));
            }
        }
        state.returned = true;
    }
    state.condition = outcome == RegisterLeafComplete;
    if (state.condition)
    {
        state.next = header.exit;
    }
    else if (outcome >= RegisterLeafResumeBase)
    {
        state.next = outcome - RegisterLeafResumeBase;
    }
}
