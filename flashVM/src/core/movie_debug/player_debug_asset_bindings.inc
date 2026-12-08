/* Copyright (c) 2026 bhgv
 * EN: Route AVM1 loadMovie operations to the preview's editor VFS.
 * RU: Направлять операции AVM1 loadMovie в VFS предпросмотра редактора.
 */


/* EN: Resolve one selected receiver while its AVM1 activation still owns it.
 * RU: Разрешить выбранный объект, пока он принадлежит кадру AVM1. */
FVM_Result queue_target(FVM_Context *context, FVM_PlayerDebugAssets &assets,
    const FVM_Value &url, const FVM_Value &target)
{
    if (target.type == FVM_VALUE_OBJECT && target.object)
    {
        return assets.push(target.object, url);
    }
    FVM_AVM1TargetInfo info;
    info.struct_size = sizeof(info);
    FVM_Value selected;
    if (fvm_avm1_get_target_info(context, &info) == FVM_OK && info.base_clip &&
        fvm_exec_scope_target(context, 0, info.target_clip, info.base_clip, &target, &selected) == FVM_OK &&
        selected.type == FVM_VALUE_OBJECT && selected.object)
    {
        return assets.push(selected.object, url);
    }
    return FVM_OK;
}


/* EN: Handle the global URL and destination operands of loadMovie.
 * RU: Обработать URL и назначение глобального вызова loadMovie. */
FVM_Result load_global(FVM_Context *context, FVM_Object *, unsigned argc, const FVM_Value *args,
    FVM_Value *out, void *borrowed)
{
    fvm_value_undefined(out);
    FVM_PlayerDebugAssets &assets = *static_cast<FVM_PlayerDebugAssets *>(borrowed);
    return argc >= 2 ? queue_target(context, assets, args[0], args[1]) : FVM_OK;
}


/* EN: Handle the URL operand of MovieClip.loadMovie on the exact receiver.
 * RU: Обработать URL вызова MovieClip.loadMovie на точном получателе. */
FVM_Result load_method(FVM_Context *, FVM_Object *target, unsigned argc, const FVM_Value *args,
    FVM_Value *out, void *borrowed)
{
    fvm_value_undefined(out);
    FVM_PlayerDebugAssets &assets = *static_cast<FVM_PlayerDebugAssets *>(borrowed);
    return target && argc ? assets.push(target, args[0]) : FVM_OK;
}


/* EN: Handle bytecode GetURL2 movie requests, preserving the normal target lookup.
 * RU: Обработать запросы GetURL2 к клипу с обычным поиском назначения. */
FVM_Result load_url(FVM_Context *context, FVM_Object *receiver, unsigned argc, const FVM_Value *args,
    FVM_Value *out, void *borrowed)
{
    if (argc == 3 && (args[2].number == FVM_AVM1_URL_LOAD_TARGET ||
        args[2].number == (FVM_AVM1_URL_LOAD_TARGET | FVM_AVM1_URL_METHOD_GET)))
    {
        return load_global(context, receiver, argc, args, out, borrowed);
    }
    fvm_value_undefined(out);
    return FVM_OK;
}


/* [GC:] EN: Admit MovieClipLoader's already resolved, counted load or unload request.
 * RU: Принять разрешённый запрос MovieClipLoader на загрузку или выгрузку. */
FVM_Result observe_load(FVM_Context *, FVM_Object *loader, FVM_Object *target,
    const char *path, size_t length, void *borrowed)
{
    FVM_PlayerDebugAssets &assets = *static_cast<FVM_PlayerDebugAssets *>(borrowed);
    return assets.queue(target, loader, path, length);
}
