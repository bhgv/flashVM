/* Copyright (c) 2026 bhgv
 * [GC:] EN: Read ByteArray, remoting values and SOL with independent reference tables.
 * RU: Читать ByteArray, удалённые значения и SOL с отдельными таблицами ссылок.
 */

/* [GC:] EN/RU: See amf3.hpp. / См. amf3.hpp. */
FVM_Result read_amf3(Script &script, const unsigned char *data, size_t size, unsigned int encoding,
                     size_t limit, unsigned int depth, FVM_Value &out, size_t &used)
{
    try
    {
        Reader reader(script.context, script.work, &script, data, size, encoding, limit, depth);
        out = reader.value(0);
        used = reader.consumed();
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
FVM_Result read_amf3_transport(FVM_Context *context, const unsigned char *data, size_t size,
                               FVM_Value &out, size_t &used)
{
    FVM_ExecutionWorkScope work(context);
    const size_t configured = context->runtime->config.memory_limit_bytes;
    size_t limit = configured ? configured : FVM_SWF_DEFAULT_LIMIT;
    return read_amf3_data(context, work, data, size, limit, out, used);
}


/* [GC:] EN/RU: See amf3.hpp. / См. amf3.hpp. */
FVM_Result read_amf3_data(FVM_Context *context, FVM_ExecutionWorkScope &work,
    const unsigned char *data, size_t size, size_t &remaining, FVM_Value &out, size_t &used)
{
    try
    {
        Reader reader(context, work, 0, data, size, FVM_AMF_ENCODING_3, remaining, 0);
        out = reader.value(0);
        remaining = reader.remaining();
        used = reader.consumed();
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
FVM_Result read_amf3_sol_fields(FVM_Context *context, const unsigned char *data, size_t size, FVM_Object **out)
{
    try
    {
        FVM_Object *owner = 0;
        const FVM_Result result = fvm_object_create(context, &owner);
        require(result == FVM_OK, result);
        FVM_ObjectRootScope retained(context, owner);
        owner->prototype = context->object_builtin_prototype;
        owner->resource_kind = FVM_RESOURCE_OBJECT;
        FVM_ExecutionWorkScope work(context);
        const size_t limit = context->runtime->config.memory_limit_bytes;
        Reader reader(context, work, 0, data, size, FVM_AMF_ENCODING_3,
                      limit ? limit : FVM_SWF_DEFAULT_LIMIT, 0);
        reader.record(*owner);
        *out = owner;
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
