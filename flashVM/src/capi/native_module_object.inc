/* Copyright (c) 2027 bhgv
 * [GC:] EN: Assemble native module namespaces without publishing partial objects.
 * RU: Собирать объекты нативных модулей без частичной публикации.
 */


/* [GC:] EN: Attach all exports to a fresh rooted object under the owner lock.
 * No guest property hooks run: only canonical own data slots are written.
 * RU: Поместить все экспорты в новый закреплённый объект под защитой владельца.
 * Гостевые обработчики свойств не вызываются: запись собственных полей. */
static FVM_Result populate_module_object(FVM_NativeModule *module, FVM_Object *object)
{
    FVM_Context *context = module->context;
    for (size_t i = 0; i < exports(*module); ++i)
    {
        const char *name = 0;
        size_t length = 0;
        FVM_Result status = export_name(module, i, &name, &length);
        if (status != FVM_OK)
        {
            return status;
        }
        fvm_detail::string key;
        status = fvm_property_key(name, length, key);
        if (status != FVM_OK)
        {
            return status;
        }
        unsigned long index = 0;
        if (fvm_object_prototype_name(context, key) ||
            (fvm_property_terminated(key) && fvm_as_index(key.c_str(), &index)) ||
            fvm_property_data(context, object->properties, key))
        {
            return FVM_INVALID_ARGUMENT;
        }
        FVM_Object *method = 0;
        status = bind_checked(module, i, name, length, 0, &method);
        if (status != FVM_OK)
        {
            return status;
        }
        FVM_ObjectRootScope keep_method(context, method);
        FVM_Value value;
        fvm_value_undefined(&value);
        value.type = FVM_VALUE_OBJECT;
        value.object = method;
        object->properties.set(key, value);
    }
    return FVM_OK;
}


/* [GC:] EN: Allocate ordinary Object storage using the VM's existing collector.
 * RU: Выделить хранилище обычного Object через существующий сборщик ВМ. */
static FVM_Result create_extension_object(FVM_Context *context, FVM_Object **out)
{
    FVM_Object *object = 0;
    const FVM_Result status = fvm_object_create(context, &object);
    if (status == FVM_OK)
    {
        object->resource_kind = FVM_RESOURCE_OBJECT;
        *out = object;
    }
    return status;
}


/* [GC:] EN/RU: See native_module.h. / См. native_module.h. */
extern "C" FVM_Result fvm_native_extension_create(FVM_Context *context, FVM_Object **out)
{
    if (!available(context) || !out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    OwnerOperation operation(context);
    return create_extension_object(context, out);
}


/* [GC:] EN/RU: See native_module.h. / См. native_module.h. */
extern "C" FVM_Result fvm_native_module_object(FVM_NativeModule *module, FVM_Object **out)
{
    if (!module || module->busy || module->revoked || !available(module->context) || !out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Context *context = module->context;
    OwnerOperation operation(context);
    const size_t first = module->leases.size();
    FVM_Object *object = 0;
    FVM_Result status = create_extension_object(context, &object);
    if (status != FVM_OK)
    {
        return status;
    }
    FVM_ObjectRootScope keep_object(context, object);
    try
    {
        status = populate_module_object(module, object);
    }
    catch (const std::bad_alloc &)
    {
        status = FVM_OUT_OF_MEMORY;
    }
    catch (...)
    {
        status = FVM_ERROR;
    }
    if (status != FVM_OK)
    {
        /* [GC:] The unpublished suffix has no active callbacks; revoke without
         * allocating and leave all older registrations untouched.
         * RU: Неопубликованный хвост без активных вызовов; отзыв без выделения
         * памяти, прежние регистрации остаются. */
        if (module->leases.size() > first)
        {
            const FVM_Result revoked = fvm_native_lease_revoke_many(context,
                module->leases.begin() + first, module->leases.size() - first);
            if (revoked != FVM_OK)
            {
                return revoked;
            }
            module->leases.resize(first);
        }
        return status;
    }
    *out = object;
    return FVM_OK;
}


/* [GC:] EN: Publish a VM Object in the explicit host namespace. Preparing a
 * new namespace is private until its entry and GC roots are installed.
 * RU: Опубликовать Object ВМ в явном пространстве хоста. Новое пространство
 * остаётся приватным до установки записи и корней сборщика. */
extern "C" FVM_Result fvm_native_extension_publish(FVM_Context *context, const char *name,
    size_t length, FVM_Object *object)
{
    if (!available(context) || !name || !length || !object || object->owner != context ||
        object->resource_kind != FVM_RESOURCE_OBJECT)
    {
        return FVM_INVALID_ARGUMENT;
    }
    OwnerOperation operation(context);
    FVM_ObjectRootScope keep_object(context, object);
    try
    {
        fvm_detail::string key;
        FVM_Result status = fvm_property_key(name, length, key);
        if (status != FVM_OK)
        {
            return status;
        }
        unsigned long index = 0;
        if (fvm_object_prototype_name(context, key) ||
            (fvm_property_terminated(key) && fvm_as_index(key.c_str(), &index)))
        {
            return FVM_INVALID_ARGUMENT;
        }
        const fvm_detail::string namespace_key(FVM_NATIVE_EXTENSION_NAMESPACE_NAME);
        const FVM_Value *entry = context->global->properties.get(namespace_key);
        if (fvm_property_find(context, context->global->accessors, namespace_key) != context->global->accessors.end() ||
            fvm_property_find(context, context->global->methods, namespace_key) != context->global->methods.end() ||
            (!entry && (fvm_property_data(context, context->global->properties, namespace_key) ||
                fvm_property_find(context, context->functions, namespace_key) != context->functions.end())))
        {
            return FVM_INVALID_ARGUMENT;
        }
        FVM_Object *space = 0;
        if (entry)
        {
            if (entry->type != FVM_VALUE_OBJECT || !entry->object ||
                entry->object->owner != context || entry->object->resource_kind != FVM_RESOURCE_OBJECT ||
                entry->object->prototype || entry->object->metatable || !entry->object->accessors.empty() ||
                !entry->object->methods.empty())
            {
                return FVM_INVALID_ARGUMENT;
            }
            space = entry->object;
        }
        else
        {
            status = create_extension_object(context, &space);
            if (status != FVM_OK)
            {
                return status;
            }
        }
        FVM_ObjectRootScope keep_space(context, space);
        FVM_Value value;
        fvm_value_undefined(&value);
        value.type = FVM_VALUE_OBJECT;
        value.object = object;
        const FVM_GCPropertyValues<fvm_detail::string>::entry *previous =
            fvm_property_data_entry(context, space->properties, key);
        space->properties.set(previous ? previous->first : key, value);
        if (!entry)
        {
            value.object = space;
            context->global->properties.set(namespace_key, value);
        }
        return FVM_OK;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
    catch (...)
    {
        return FVM_ERROR;
    }
}


/* [GC:] EN/RU: See native_module.h. / См. native_module.h. */
extern "C" FVM_Result fvm_native_extension_unpublish(FVM_Context *context, const char *name,
    size_t length, FVM_Object *expected)
{
    if (!available(context) || !name || !length || !expected || expected->owner != context)
    {
        return FVM_INVALID_ARGUMENT;
    }
    OwnerOperation operation(context);
    try
    {
        fvm_detail::string key;
        const FVM_Result status = fvm_property_key(name, length, key);
        if (status != FVM_OK)
        {
            return status;
        }
        const FVM_Value *entry = context->global->properties.get(FVM_NATIVE_EXTENSION_NAMESPACE_NAME);
        if (!entry || entry->type != FVM_VALUE_OBJECT || !entry->object ||
            entry->object->owner != context || entry->object->resource_kind != FVM_RESOURCE_OBJECT)
        {
            return FVM_NOT_FOUND;
        }
        FVM_Object *space = entry->object;
        const FVM_GCPropertyValues<fvm_detail::string>::entry *found =
            fvm_property_data_entry(context, space->properties, key);
        if (!found || found->second.type != FVM_VALUE_OBJECT || found->second.object != expected)
        {
            return FVM_NOT_FOUND;
        }
        /* EN: Copy the key before erasing the entry that owns its bytes.
         * RU: Скопировать ключ до удаления владеющей им записи. */
        const fvm_detail::string own_key(found->first);
        space->properties.erase(own_key);
        return FVM_OK;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
    catch (...)
    {
        return FVM_ERROR;
    }
}
