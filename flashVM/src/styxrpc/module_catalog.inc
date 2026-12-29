/* Copyright (c) 2026 bhgv
 * EN: Install checked path catalogs using module_import.c validation.
 * RU: Установка каталогов путей с проверками из module_import.c.
 */


/* [ASINC] EN: Resolve an exact catalog path and use the ordinary typed loader.
 * RU: Разрешить точный путь каталога и вызвать обычный типизированный загрузчик. */
static FVM_Result load_path(FVM_Context *context, FVM_Object *unused, unsigned argc,
    const FVM_Value *args, FVM_Value *out, void *state)
{
    const FVM_StyxRpcModuleCatalog *catalog = state;
    const char *path;
    size_t length, index;
    (void)unused;
    if (argc != 1 || args->type != FVM_VALUE_STRING || !args->string)
    {
        return FVM_INVALID_ARGUMENT;
    }
    path = args->string;
    length = fvm_value_string_size(args);
    if (length && path[0] == '/')
    {
        ++path;
        --length;
    }
    for (index = 0; index < catalog->count; ++index)
    {
        const FVM_StyxRpcLoadSpec *spec = catalog->modules + index;
        if (strlen(spec->path) == length && !memcmp(spec->path, path, length))
        {
            return fvm_styxrpc_module_load(context, spec, out);
        }
    }
    return FVM_NOT_FOUND;
}


/* [GC:] EN/RU: See flashvm/styxrpc_module.h. / См. flashvm/styxrpc_module.h. */
FVM_Result fvm_styxrpc_module_loader_install(FVM_Context *context, const char *global,
    const FVM_StyxRpcModuleCatalog *catalog)
{
    size_t i, j;
    if (!context || !global || !*global || !catalog || !catalog->modules || !catalog->count)
    {
        return FVM_INVALID_ARGUMENT;
    }
    for (i = 0; i < catalog->count; ++i)
    {
        if (!checked(catalog->modules + i) || catalog->modules[i].path[0] == '/')
        {
            return FVM_INVALID_ARGUMENT;
        }
        for (j = 0; j < i; ++j)
        {
            if (!strcmp(catalog->modules[i].path, catalog->modules[j].path))
            {
                return FVM_INVALID_ARGUMENT;
            }
        }
    }
    return fvm_register_function(context, global, load_path, (void *)catalog);
}
