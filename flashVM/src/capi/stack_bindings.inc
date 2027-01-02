/* Copyright (c) 2027 bhgv
 * EN: Rooted callbacks and native bindings.
 * RU: Удерживаемые обработчики и нативные привязки.
 * Included by stack_c.cpp. / Включается в stack_c.cpp.
 */

/* [GC:] Register stack rooted. */
/* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
extern "C" FVM_Result fvm_stack_register_rooted(
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    FVM_Context *c,
    const char *name,
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    FVM_StackFunction cb,
    void *ud,
    FVM_Object *root)
/* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
{
    return name ? fvm_stack_register_rooted_bytes(c, name, std::strlen(name), cb, ud, root) : FVM_INVALID_ARGUMENT;
}


/* [GC:] Publish a counted stack registration with its traced capture atomically. */
extern "C" FVM_Result fvm_stack_register_rooted_bytes(
    FVM_Context *c, const char *name, size_t size, FVM_StackFunction callback, void *userdata, FVM_Object *root)
{
    if (!c || !name || !size || !callback || (root && root->owner != c))
    {
        return FVM_INVALID_ARGUMENT;
    }
    try
    {
        fvm_detail::string key;
        FVM_Result result = fvm_property_key(name, size, key);
        if (result != FVM_OK)
        {
            return result;
        }
        FVM_StackEntry entry;
        entry.callback = callback;
        entry.userdata = userdata;
        entry.root = root;
        FVM_StackEntry &registration = c->stack_functions[key];
        if (registration.root && registration.root != entry.root)
        {
            fvm_gc_add_loss(c->gc_background.loss_debt, 1);
        }
        registration = entry;
        fvm_gc_registry_root(c->native_stack_refs, &registration, entry.root);
        return FVM_OK;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}


/* [GC:] Create callable rooted. */
/* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
extern "C" FVM_Result fvm_callable_create_rooted(
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    FVM_Context *c,
    FVM_StackFunction cb,
    void *ud,
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    FVM_Object *root,
    FVM_Object **out)
/* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
{ /* [GC:] Выбираем безопасную ветку обработки состояния сборки или корней. */
    if (!c || (root && root->owner != c))
    { /* [GC:] Возвращаем результат операции сборщика или защиты корней. */
        return FVM_INVALID_ARGUMENT;
    }
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    FVM_Result r = fvm_callable_create(c, cb, ud, out);
    /* [GC:] Выбираем безопасную ветку обработки состояния сборки или корней. */
    if (r == FVM_OK)
    { /* [GC:] Сохраняем захваченный объект как трассируемый корень нативного обработчика. */
        (*out)->callable.root = root;
    }
    /* [GC:] Возвращаем результат операции сборщика или защиты корней. */
    return r;
    /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
}

namespace
{ /* Convert signed public indices without overflowing on INT_MIN. */


/* Read position of stack. */
FVM_Result stack_position(FVM_Stack *stack, int index, size_t *position)
{
    if (!stack || !position || index == 0)
    {
        return FVM_INVALID_ARGUMENT;
    }
    size_t count = stack->values.size();
    if (index > 0)
    {
        *position = (size_t)index - 1;
        return *position < count ? FVM_OK : FVM_INVALID_ARGUMENT;
    }
    size_t distance = (size_t)(-(index + 1)) + 1;
    if (distance > count)
    {
        return FVM_INVALID_ARGUMENT;
    }
    *position = count - distance;
    return FVM_OK;
}
} // namespace

extern "C"
{


/* Compute and return stack context. */
FVM_Context *fvm_stack_context(FVM_Stack *stack)
{
    return stack ? stack->context : 0;
}


/* Register stack cfunction. */


/* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
FVM_Result fvm_stack_register_cfunction(
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    FVM_Context *context,
    const char *name,
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    FVM_CFunction callback,
    FVM_Object *root)
/* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
{
    return name ? fvm_stack_register_cfunction_bytes(context, name, std::strlen(name), callback, root)
                : FVM_INVALID_ARGUMENT;
}


/* Preserve complete counted input through the existing stack contract. */
FVM_Result fvm_stack_register_cfunction_bytes(
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    FVM_Context *context,
    const char *name,
    size_t size,
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    FVM_CFunction callback,
    FVM_Object *root)
/* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
{ /* [GC:] Выбираем безопасную ветку обработки состояния сборки или корней. */
    if (!context || !name || !size || !callback || (root && root->owner != context))
    { /* [GC:] Возвращаем результат операции сборщика или защиты корней. */
        return FVM_INVALID_ARGUMENT;
    }
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    FVM_StackEntry entry;

    /* Computation / Вычисление и обновление состояния. */
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    entry.cfunction = callback;
    /* [GC:] Сохраняем захваченный объект как трассируемый корень нативного обработчика. */
    entry.root = root;
    /* [GC:] Сохраняем корректное состояние сборщика при исключениях. */
    try
    /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
    {
        fvm_detail::string key;
        FVM_Result normalized = fvm_property_key(name, size, key);
        if (normalized != FVM_OK)
        {
            return normalized;
        }

        /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
        FVM_StackEntry &registration = context->stack_functions[key];
        if (registration.root && registration.root != entry.root)
        {
            fvm_gc_add_loss(context->gc_background.loss_debt, 1);
        }
        registration = entry;
        fvm_gc_registry_root(context->native_stack_refs, &registration, entry.root);
        /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
    }
    /* [GC:] Сохраняем корректное состояние сборщика при исключениях. */
    catch (...)
    /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
    { /* [GC:] Возвращаем результат операции сборщика или защиты корней. */
        return FVM_OUT_OF_MEMORY;
        /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
    }
    /* [GC:] Возвращаем результат операции сборщика или защиты корней. */
    return FVM_OK;
    /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
}


}
