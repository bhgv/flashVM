/* Copyright (c) 2026 bhgv
 * EN: Expose legacy numbered load and unload intrinsics through the owner queue.
 * RU: Реализовать прежние функции загрузки и выгрузки уровней через очередь владельца.
 */


/* EN: Coerce the numeric selector and write its canonical name to borrowed buffer.
 * RU: Преобразовать числовой selector и записать его каноническое имя в buffer. */
static FVM_Result numbered_name(FVM_Context *context, const FVM_Value *selector,
                                char *buffer, FVM_Value *target)
{
    FVM_Value level;
    FVM_Result status = fvm_exec_to_number(context, 0, selector, &level);
    if (status != FVM_OK)
    {
        return status;
    }
    if (!(level.number >= 0 && level.number <= (double)FVM_AVM1_MOVIE_LEVEL_MAX) ||
        level.number != (double)(unsigned long)level.number)
    {
        return FVM_INVALID_ARGUMENT;
    }
    sprintf(buffer, "_level%lu", (unsigned long)level.number);
    return fvm_value_string(target, buffer);
}


/* [GC:] EN: Queue loadMovieNum or loadVariablesNum using the binding's request flags.
 * RU: Поставить loadMovieNum или loadVariablesNum в очередь с флагами привязки. */
static FVM_Result load_numbered_builtin(FVM_Context *context,
                                        FVM_Object *receiver,
                                        unsigned int argc,
                                        const FVM_Value *args,
                                        FVM_Value *result,
                                        void *userdata)
{
    const FVM_DesktopLoadBuiltin *builtin = (const FVM_DesktopLoadBuiltin *)userdata;
    char name[FVM_DESKTOP_LEVEL_NAME_BYTES];
    FVM_Value target;
    FVM_Result status;
    (void)receiver;
    if (result)
    {
        fvm_value_undefined(result);
    }
    if (!args || argc < FVM_DESKTOP_NUMBERED_LOAD_MIN_ARGS || argc > FVM_DESKTOP_NUMBERED_LOAD_MAX_ARGS)
    {
        return FVM_INVALID_ARGUMENT;
    }
    status = numbered_name(context, args + FVM_DESKTOP_NUMBERED_LEVEL_INDEX, name, &target);
    if (status != FVM_OK)
    {
        return status;
    }
    if (argc == FVM_DESKTOP_NUMBERED_LOAD_MAX_ARGS &&
        args[FVM_DESKTOP_NUMBERED_METHOD_INDEX].type != FVM_VALUE_UNDEFINED)
    {
        const FVM_Value *method = args + FVM_DESKTOP_NUMBERED_METHOD_INDEX;
        if (method->type != FVM_VALUE_STRING || fvm_value_string_size(method) != strlen("GET") ||
            memcmp(method->string, "GET", strlen("GET")))
        {
            return FVM_UNSUPPORTED;
        }
    }
    return fvm_exec_url(context, args, &target, builtin->flags);
}


/* [GC:] EN: Queue unloadMovieNum through the same empty-URL operation as GetURL2.
 * RU: Поставить unloadMovieNum в очередь той же операцией с пустым URL, что и GetURL2. */
static FVM_Result unload_numbered_builtin(FVM_Context *context,
                                          FVM_Object *receiver,
                                          unsigned int argc,
                                          const FVM_Value *args,
                                          FVM_Value *result,
                                          void *userdata)
{
    char name[FVM_DESKTOP_LEVEL_NAME_BYTES];
    FVM_Value target, empty;
    FVM_Result status;
    (void)receiver;
    (void)userdata;
    if (result)
    {
        fvm_value_undefined(result);
    }
    if (!args || argc != FVM_DESKTOP_UNLOAD_MAX_ARGS)
    {
        return FVM_INVALID_ARGUMENT;
    }
    status = numbered_name(context, args, name, &target);
    if (status != FVM_OK)
    {
        return status;
    }
    fvm_value_string(&empty, "");
    return fvm_exec_url(context, &empty, &target, FVM_AVM1_URL_LOAD_TARGET);
}
