/* Copyright (c) 2027 bhgv
 * [GC:] EN: Construct built-in AVM2 errors without resolving script names.
 * RU: Создать встроенные ошибки AVM2 без поиска скриптовых имён.
 */
#include "../avm2/host_bindings.hpp"

namespace fvm_fre
{


/* EN: Select the exact short or qualified class spelling after UTF-8 validation.
 * RU: Разрешить точное короткое или полное имя класса после проверки UTF-8. */
static fvm_avm2::GlobalNative named_error(const char *text, size_t length)
{
    const size_t prefix = !std::strncmp(text,"flash.errors::",14) ? 14U :
        !std::strncmp(text,"flash.errors.",13) ? 13U : 0U;
    FVM_Value name;
    fvm_value_string_bytes(&name,text+prefix,length-prefix);
    return fvm_avm2::error_class(name,prefix != 0);
}


/* [GC:] EN: Only primitive message and exact int32 code are eligible. Reserve
 * the three public fields, private tag, text and both root cells before allocation.
 * RU: Допустимы только строка сообщения и точный код int32. До выделения
 * учесть три публичных поля, метку класса, текст и обе ячейки корня. */
static FREResult new_error(Frame &frame, FVM_ExecutionWorkScope &work, fvm_avm2::GlobalNative kind,
    uint32_t argc, FREObject *argv, FREObject *out)
{
    if (argc > 2)
    {
        return FRE_INVALID_ARGUMENT;
    }
    FVM_Value args[2];
    for (uint32_t i = 0; i < argc; ++i)
    {
        const FVM_Value *entry = frame.find(argv[i]);
        if (!entry)
        {
            return FRE_INVALID_OBJECT;
        }
        if (entry->metatable || entry->type != (i ? FVM_VALUE_NUMBER : FVM_VALUE_STRING))
        {
            return FRE_TYPE_MISMATCH;
        }
        if (i && (!(entry->number >= FVM_INT32_MIN_NUMBER && entry->number <= FVM_INT32_MAX_NUMBER) ||
            entry->number != std::floor(entry->number)))
        {
            return FRE_INVALID_ARGUMENT;
        }
        args[i] = *entry;
    }
    const size_t cost = sizeof(FVM_Object)+6U*sizeof(FVM_Value)+1U;
    const size_t bytes = argc ? args[0].string_size : 0;
    if (frame.available < cost || bytes > frame.available-cost)
    {
        return FRE_INSUFFICIENT_MEMORY;
    }
    FVM_Value value;
    FVM_Result status = work.step();
    if (status == FVM_OK && argc)
    {
        status = fvm_native_result(frame.owner,FVM_OK,args);
    }
    if (status == FVM_OK)
    {
        status = fvm_avm2::construct_error(frame.owner,kind,argc,args,value);
    }
    if (status != FVM_OK)
    {
        return fvm_fre_collections::result(status);
    }
    FVM_ObjectRootScope root(frame.owner,value.object);
    const FREResult stored = frame.store(value,out,true);
    if (stored == FRE_OK)
    {
        frame.available -= cost+bytes-2U*sizeof(FVM_Value);
    }
    return stored;
}
}
