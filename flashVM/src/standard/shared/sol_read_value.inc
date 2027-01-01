/* Copyright (c) 2027 bhgv
 * [GC:] EN: Bare AMF0 entry points. RU: Чтение отдельной записи AMF0. */


/* [GC:] EN/RU: See sol.hpp. / См. sol.hpp. */
FVM_Result read_value(FVM_Context *context, FVM_Object *factories, const void *input, size_t size,
    FVM_Value *out, size_t *consumed, FVM_ExecutionWorkScope *work)
{
    return read_value(context, factories, input, size, out, consumed, work, 0);
}


/* [GC:] EN/RU: See sol.hpp. / См. sol.hpp. */
FVM_Result read_value(FVM_Context *context, FVM_Object *factories, const void *input, size_t size,
    FVM_Value *out, size_t *consumed, FVM_ExecutionWorkScope *work, size_t *remaining)
{
    if (!context || !input || !size || size > FVM_SOL_MAX_BYTES || !out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    try
    {
        FVM_NativeCallGuard guard(context);
        Reader reader(context, factories, input, size, 0, 0, 0, work, remaining);
        *out = reader.bare(consumed);
        return FVM_OK;
    }
    catch (const Failure &error)
    {
        return error.result;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}
