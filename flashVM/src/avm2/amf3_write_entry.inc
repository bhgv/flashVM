/* Copyright (c) 2026 bhgv
 * [GC:] EN: Encode ByteArray, remoting values and local SOL fields.
 * RU: Кодировать ByteArray, удалённые значения и локальные поля SOL.
 */

    /* EN: Write one primitive or compound value within depth and execution budgets.
     * RU: Записать одно простое или составное значение в пределах глубины и бюджета. */
    void value(const FVM_Value &item, unsigned int depth)
    {
        require(depth <= FVM_AMF3_DEPTH_LIMIT, FVM_UNSUPPORTED);
        const FVM_Result status = work_.step();
        require(status == FVM_OK, status);
        switch (item.type)
        {
        case FVM_VALUE_NUMBER:
            number(item.number);
            break;
        case FVM_VALUE_STRING:
            *append(1) = AmfString;
            string(item.string, fvm_string_size(item));
            break;
        case FVM_VALUE_OBJECT:
            object(item, depth);
            break;
        case FVM_VALUE_BOOLEAN:
            *append(1) = item.boolean ? AmfTrue : AmfFalse;
            break;
        case FVM_VALUE_NULL:
            *append(1) = AmfNull;
            break;
        default:
            *append(1) = AmfUndefined;
        }
    }


    /* EN: Transfer the completed buffer to its caller. / RU: Передать готовый буфер вызывающей стороне. */
    void publish(Bytes &out)
    {
        out.swap(output_.data);
    }
};
}


/* EN/RU: See amf3.hpp. / См. amf3.hpp. */
FVM_Result write_amf3(Script &script, const FVM_Value &value, size_t limit, size_t capacity, unsigned int depth, Bytes &out)
{
    try
    {
        Writer writer(script.context, script.work, &script, limit, capacity, depth);
        writer.value(value, 0);
        writer.publish(out);
        return FVM_OK;
    }
    catch (const fvm_sol::Failure &failure)
    {
        return failure.result;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}


/* [GC:] EN/RU: See amf3.hpp. / См. amf3.hpp. */
FVM_Result write_amf3_transport(FVM_Context *context, const FVM_Value &value, size_t capacity, Bytes &out)
{
    FVM_ExecutionWorkScope work(context);
    const size_t configured = context->runtime->config.memory_limit_bytes;
    const size_t limit = configured ? configured : FVM_SWF_DEFAULT_LIMIT;
    return write_amf3_data(context, work, value, limit, capacity, out);
}


/* [GC:] EN/RU: See amf3.hpp. / См. amf3.hpp. */
FVM_Result write_amf3_data(FVM_Context *context, FVM_ExecutionWorkScope &work, const FVM_Value &value,
    size_t limit, size_t capacity, Bytes &out)
{
    try
    {
        Writer writer(context, work, 0, limit, std::min(limit, capacity), 0);
        writer.value(value, 0);
        writer.publish(out);
        return FVM_OK;
    }
    catch (const fvm_sol::Failure &failure)
    {
        return failure.result;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}


/* [GC:] EN/RU: See amf3.hpp. / См. amf3.hpp. */
FVM_Result write_amf3_sol_fields(FVM_Context *context, FVM_Object &owner, Bytes &header)
{
    try
    {
        FVM_ExecutionWorkScope work(context);
        const size_t configured = context->runtime->config.memory_limit_bytes;
        const size_t limit = configured ? configured : FVM_SWF_DEFAULT_LIMIT;
        Writer writer(context, work, 0, limit, std::min(limit, static_cast<size_t>(FVM_SOL_MAX_BYTES)), 0);
        writer.record(owner, header);
        return FVM_OK;
    }
    catch (const fvm_sol::Failure &failure)
    {
        return failure.result;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}
