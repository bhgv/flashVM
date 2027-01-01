/* Copyright (c) 2027 bhgv
 * [GC:] EN: One lease path for named functions and the context dispatcher.
 * RU: Общие регистрации для отдельных функций и диспетчера контекста.
 */


/* EN: Accept only exact nonempty UTF-8 keys without embedded terminators.
 * RU: Проверить точное непустое имя UTF-8 без внутренних нулей. */
bool valid_key(const char *name, size_t length)
{
    return name && length && length <= FVM_FRE_NAME_LIMIT && !std::memchr(name,0,length) &&
        fvm_utf8_validate(name,length,0) == FVM_UTF8_OK;
}


/* [GC:] EN: Enter a live lease on owner. The receiver is unused. Marshal argc
 * borrowed argv values and copy the successful result to out.
 * RU: Войти в живую регистрацию owner без использования получателя.
 * Передать argc аргументов argv и записать успешный результат в out. */
FVM_Result invoke(FVM_Context *owner, FVM_Object *, unsigned int argc,
    const FVM_Value *argv, FVM_Value *out, void *userdata)
{
    FREBinding *binding = static_cast<FREBinding *>(userdata);
    FVM_FREContext *context = binding->context;
    FVM_FREExtension *extension = context->extension;
    if (owner != extension->owner || !available(owner) || extension->busy)
    {
        return FVM_INVALID_ARGUMENT;
    }
    Operation operation(extension, context);
    if (binding == &context->dispatcher)
    {
        if (!argc || !argv || argv[0].type != FVM_VALUE_STRING || argv[0].metatable ||
            !valid_key(argv[0].string,fvm_value_string_size(argv)))
        {
            return FVM_INVALID_ARGUMENT;
        }
        try
        {
            FRETable::iterator entry = context->functions.find(
                fvm_detail::string(argv[0].string,fvm_value_string_size(argv)));
            if (entry == context->functions.end())
            {
                return FVM_NOT_FOUND;
            }
            binding = &entry->second;
        }
        catch (...)
        {
            return FVM_OUT_OF_MEMORY;
        }
        ++argv;
        --argc;
    }
    return fvm_fre_invoke(owner, context->token, binding->call, binding->data, argc, argv, out);
}


/* [GC:] EN: The caller holds the operation guard. Reserve a revocation
 * slot before creating the Function. Publish only after pinning succeeds.
 * RU: Вызывающий удерживает защиту операции. До создания Function занять
 * место для отзыва. Выдать объект только после успешного закрепления. */
FVM_Result issue_function(FVM_FREContext *context, FREBinding &binding, FVM_Object **out)
{
    FVM_Context *owner = context->extension->owner;
    if (!binding.function)
    {
        context->leases.push_back(0);
        FVM_NativeLease &lease = context->leases.back();
        FVM_Object *function = 0;
        FVM_Result status = fvm_native_lease_create(owner, invoke, &binding, 0, &function, &lease);
        if (status == FVM_OK)
        {
            status = fvm_gc_pin(owner, function);
            if (status != FVM_OK)
            {
                fvm_native_lease_revoke(owner, lease);
            }
        }
        if (status != FVM_OK)
        {
            context->leases.pop_back();
            return status;
        }
        binding.function = function;
    }
    *out = binding.function;
    return FVM_OK;
}


/* [GC:] EN: The host has reclaimed owner from the broker and revoked the
 * native leases. Drop any separately rooted export before the FRE pin.
 * A local-only or explicitly retired function has no broker entry.
 * RU: Хост уже вернул кучу и отозвал регистрации. Перед закреплением FRE
 * снять отдельный корень брокера, если функция ещё экспортирована. */
void release_function(FVM_Context *owner, FVM_Object *function)
{
    if (owner->broker)
    {
        fvm_context_function_revoke(owner, function);
    }
    fvm_gc_unpin(owner, function);
}
