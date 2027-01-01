/* Copyright (c) 2027 bhgv
 * EN: Shared static and bound AIR factory and disposal calls.
 * RU: Общие статические и связанные вызовы создания и завершения AIR.
 */


/* [GC:] EN: Check the calling movie even on an extracted method. klass
 * distinguishes the class object from its instances. Read count operands
 * from args and publish the result in out on the owning VM thread.
 * RU: Проверить вызывающий фильм и для извлечённого метода. klass
 * отличает объект класса от экземпляра. Читать count операндов args,
 * результат передать в out в потоке владельца VM. */
static FVM_Result extension_method(FVM_Context *context, const FVM_Value &receiver,
    GlobalNative klass, const FVM_Value &name, size_t count, const FVM_Value *args, FVM_Value &out)
{
    if (!air_permissions_admitted(context))
    {
        return FVM_NOT_FOUND;
    }
    const bool create = klass == NativeExtensionContext;
    const bool load = create && core_name(name, "loadExtension") &&
        fvm_avm2_domain_plan(context->avm2_calling_movie)->swf_version >= fvm_air::Air50Header;
    if (!load && !core_name(name, create ? "createExtensionContext" : "dispose"))
    {
        return FVM_NOT_FOUND;
    }
    if (count != (create ? 2U : 0U))
    {
        return raise_error(context, NativeArgumentError, "ExtensionContext argument count",
            FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    if (create)
    {
        const FVM_Result result = load ? fvm_fre_air_load(context, args, out) :
            fvm_fre_air_create(context, args, out);
        if (result == FVM_INVALID_ARGUMENT)
        {
            return raise_error(context, NativeArgumentError, "Invalid extension ID, folder or context type",
                FVM_AVM2_COERCION_ERROR);
        }
        return result;
    }
    fvm_value_undefined(&out);
    return fvm_fre_air_dispose(context, receiver.object);
}
