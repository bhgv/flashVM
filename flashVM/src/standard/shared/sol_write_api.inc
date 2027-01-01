/* Copyright (c) 2026 bhgv
 * EN: Expose bounded AMF0 encoding entry points for local and HTTP messages.
 * RU: Точки входа ограниченного кодирования локальных и HTTP-сообщений AMF0.
 */
/* [GC:] EN/RU: See sol.hpp. / См. sol.hpp. */
FVM_Result write_arguments(FVM_Context *context, unsigned int count, const FVM_Value *values, size_t limit,
    Bytes &out)
{
    try
    {
        FVM_NativeCallGuard guard(context);
        Writer writer(context, limit, true);
        writer.arguments(count, values, out);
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
}


/* [GC:] EN/RU: See sol.hpp. / См. sol.hpp. */
FVM_Result fvm_sol::write_remoting(FVM_Context *context, unsigned int count, const FVM_Value *values, size_t limit,
    bool arguments, Bytes &out, FVM_ExecutionWorkScope *work)
{
    return write_remoting(context, count, values, limit, arguments, out, work, FVM_UNSUPPORTED);
}


/* [GC:] EN/RU: See sol.hpp. / См. sol.hpp. */
FVM_Result fvm_sol::write_remoting(FVM_Context *context, unsigned int count, const FVM_Value *values, size_t limit,
    bool arguments, Bytes &out, FVM_ExecutionWorkScope *work, FVM_Result space_error)
{
    if (!context || (count && !values) || (!arguments && count != 1))
    {
        return FVM_INVALID_ARGUMENT;
    }
    try
    {
        FVM_NativeCallGuard guard(context);
        Writer writer(context, limit, false, 0, 0, true, work, space_error);
        writer.remoting(count, values, arguments, out);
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
