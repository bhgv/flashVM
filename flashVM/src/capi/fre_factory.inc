/* Copyright (c) 2027 bhgv
 * [GC:] EN: Per-owner AIR factories, explicitly published by the host.
 * Script instances borrow the existing context leases until disposal.
 * RU: Фабрики AIR каждого владельца, явно опубликованные хостом.
 * Экземпляры AS3 используют существующие регистрации до завершения.
 */


/* EN: Validate a counted ID as nonempty ASCII segments. Keep dot separators
 * out of empty segments and reject NUL before any terminated comparison.
 * RU: Проверить непустые части ASCII-имени. Исключить пустые части между
 * точками и нули до сравнения строк с терминатором. */
static bool extension_identity(const char *text, size_t length)
{
    if (!text || !length || length > FVM_FRE_NAME_LIMIT)
    {
        return false;
    }
    bool separator = true;
    for (size_t i = 0; i < length; ++i)
    {
        const char ch = text[i];
        if ((ch == '.' && separator) ||
            !(ch == '.' || ch == '-' || ch == '_' || (ch >= 'A' && ch <= 'Z') ||
              (ch >= 'a' && ch <= 'z') || (ch >= '0' && ch <= '9')))
        {
            return false;
        }
        separator = ch == '.';
    }
    return !separator;
}


/* EN: Find an exact ID in this owner only, borrowing the result until
 * the next extension operation on this thread. No global module lookup.
 * RU: Найти точное имя у данного владельца до следующей операции
 * с расширением в этом потоке. Глобального поиска модулей нет. */
static FVM_FREExtension *published_extension(FVM_Context *owner, const char *name, size_t size)
{
    for (FVM_FREExtension *it = owner->fre_extensions; it; it = it->published_next)
    {
        if (std::strlen(it->identity) == size && !std::memcmp(it->identity, name, size))
        {
            return it;
        }
    }
    return 0;
}


/* EN/RU: Contract in flashvm/fre.h. / Условия в flashvm/fre.h. */
extern "C" FVM_Result fvm_fre_extension_publish(FVM_FREExtension *extension,
    const char *identity, size_t guest_limit)
{
    if (!extension || extension->busy || !available(extension->owner) ||
        extension->identity[0] || !guest_limit || !identity || !valid_text(identity))
    {
        return FVM_INVALID_ARGUMENT;
    }
    const size_t size = std::strlen(identity);
    if (!extension_identity(identity, size) || published_extension(extension->owner, identity, size))
    {
        return FVM_INVALID_ARGUMENT;
    }
    std::memcpy(extension->identity, identity, size + 1);
    extension->guest_limit = guest_limit;
    extension->published_next = extension->owner->fre_extensions;
    extension->owner->fre_extensions = extension;
    return FVM_OK;
}


/* [GC:] EN: Null is a normal lookup miss. Copy the counted AS3 type before
 * entering trusted code. Keep the new child reachable even if making its
 * event target fails and a lease cannot yet be retired.
 * RU: Отсутствие расширения даёт null. Копировать тип из AS3 до вызова
 * доверенного кода. Сохранить доступ к экземпляру даже при отказе создания
 * цели событий и невозможности немедленного отзыва регистрации. */
FVM_Result fvm_fre_air_create(FVM_Context *owner, const FVM_Value *args, FVM_Value &out)
{
    if (!available(owner) || !args || args[0].type != FVM_VALUE_STRING || args[0].metatable ||
        !extension_identity(args[0].string, fvm_value_string_size(args)))
    {
        return FVM_INVALID_ARGUMENT;
    }
    char type[FVM_FRE_NAME_LIMIT + 1];
    if (args[1].type != FVM_VALUE_NULL)
    {
        if (args[1].type != FVM_VALUE_STRING || args[1].metatable)
        {
            return FVM_INVALID_ARGUMENT;
        }
        const size_t length = fvm_value_string_size(args + 1);
        if (length && !valid_key(args[1].string, length))
        {
            return FVM_INVALID_ARGUMENT;
        }
        if (length)
        {
            std::memcpy(type, args[1].string, length);
        }
        type[length] = 0;
    }
    FVM_FREExtension *extension = published_extension(owner, args[0].string, fvm_value_string_size(args));
    const char *kind = args[1].type == FVM_VALUE_NULL ? 0 : type;
    fvm_value_undefined(&out);
    out.type = FVM_VALUE_NULL;
    if (!extension || !extension->init || extension->guest_count >= extension->guest_limit)
    {
        return FVM_OK;
    }
    FVM_FREContext *context = 0;
    FVM_Result result = fvm_fre_context_create(extension, kind, &context);
    if (result != FVM_OK)
    {
        return result == FVM_ERROR || result == FVM_UNSUPPORTED ? FVM_OK : result;
    }
    context->guest_next = extension->guests;
    extension->guests = context;
    ++extension->guest_count;
    FVM_Object *proxy = 0;
    result = fvm_fre_context_object(context, &proxy);
    if (result == FVM_OK)
    {
        try
        {
            fvm_value_boolean(&proxy->indexed[FvmFreAirSlot], 1);
            fvm_native_lease_mark_air_call(context->dispatcher.function);
            out.type = FVM_VALUE_OBJECT;
            out.object = proxy;
            return FVM_OK;
        }
        catch (...)
        {
            result = FVM_OUT_OF_MEMORY;
        }
    }
    const FVM_Result cleanup = fvm_fre_context_dispose(context);
    return cleanup == FVM_OK ? result : cleanup;
}


/* EN: Query or consume a single pending activation on the owner thread.
 * RU: Проверить состояние или выполнить единственный запуск в потоке владельца. */
static FVM_Result extension_state(FVM_FREExtension *extension, bool load, FVM_Value &out)
{
    if (load && extension->pending)
    {
        Operation operation(extension, 0);
        const FVM_Result result = activate_extension(extension);
        if (result == FVM_ERROR)
        {
            return result;
        }
    }
    fvm_value_boolean(&out, extension->init != 0);
    return FVM_OK;
}


/* [GC:] EN: Activate a previously checked registration, never a path
 * supplied by a movie. Repeated loads observe the first outcome.
 * RU: Запустить проверенную регистрацию без доступа к путям из фильма.
 * Повторная загрузка возвращает результат первой попытки. */
FVM_Result fvm_fre_air_load(FVM_Context *owner, const FVM_Value *args, FVM_Value &out)
{
    if (!available(owner) || !args || args[0].type != FVM_VALUE_STRING || args[0].metatable ||
        !extension_identity(args[0].string, fvm_value_string_size(args)) || args[1].type != FVM_VALUE_NULL)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_FREExtension *extension = published_extension(owner, args[0].string, fvm_value_string_size(args));
    if (!extension)
    {
        fvm_value_boolean(&out, 0);
        return FVM_OK;
    }
    return extension_state(extension, true, out);
}


/* [GC:] EN: A dead lease leaves a typed tombstone. Only the original
 * target with a live dispatcher can end a guest instance.
 * RU: Отозванная регистрация сохраняет тип. Завершить экземпляр может
 * только исходная цель с живым диспетчером. */
FVM_Result fvm_fre_air_dispose(FVM_Context *owner, FVM_Object *proxy)
{
    if (!available(owner) || !proxy || proxy->owner != owner ||
        proxy->resource_kind != FVM_RESOURCE_AVM2_EVENT_DISPATCHER || !proxy->indexed.get(FvmFreAirSlot))
    {
        return FVM_INVALID_ARGUMENT;
    }
    const FVM_Value *entry = proxy->indexed.get(FvmFreCallSlot);
    if (!entry || entry->type != FVM_VALUE_OBJECT || !fvm_native_lease_function(entry->object))
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (!fvm_native_lease_active(entry->object))
    {
        return FVM_OK;
    }
    FREBinding *binding = static_cast<FREBinding *>(fvm_native_lease_data(entry->object, invoke));
    if (!binding || binding != &binding->context->dispatcher || binding->context->proxy != proxy ||
        binding->context->extension->owner != owner)
    {
        return FVM_INVALID_ARGUMENT;
    }
    return fvm_fre_context_dispose(binding->context);
}


/* [GC:] EN: Close guest instances outside collection. A throwing finalizer
 * consumes its child. A busy lease leaves the factory valid for another try.
 * RU: Закрыть экземпляры AS3 вне GC. Исключение финализатора уничтожает
 * экземпляр. Занятая регистрация оставляет фабрику для повторного закрытия. */
static FVM_Result release_guests(FVM_FREExtension *extension)
{
    FVM_Result result = FVM_OK;
    while (extension->guests)
    {
        const FVM_Result status = fvm_fre_context_dispose(extension->guests);
        if (status != FVM_OK && status != FVM_ERROR)
        {
            return status;
        }
        if (status == FVM_ERROR)
        {
            result = status;
        }
    }
    if (extension->owner && extension->identity[0])
    {
        FVM_FREExtension **link = &extension->owner->fre_extensions;
        while (*link && *link != extension)
        {
            link = &(*link)->published_next;
        }
        if (*link)
        {
            *link = extension->published_next;
        }
    }
    return result;
}
