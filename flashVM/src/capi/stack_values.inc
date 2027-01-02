/* Copyright (c) 2027 bhgv
 * EN: Stack positions, primitive values and table operations.
 * RU: Позиции стека, примитивные значения и операции с таблицами.
 * Included by stack_c.cpp. / Включается в stack_c.cpp.
 */

extern "C"
{

/* Compute and return stack settop. */
FVM_Result fvm_stack_settop(FVM_Stack *stack, int index)
{
    if (!stack)
    {
        return FVM_INVALID_ARGUMENT;
    }

    /* Initialization / Инициализация локального состояния. */
    size_t count = stack->values.size();
    size_t target;
    if (index >= 0)
    {
        target = (size_t)index;
    }
    else
    {
        size_t distance = (size_t)(-(index + 1));
        if (distance > count)
        {
            return FVM_INVALID_ARGUMENT;
        }
        target = count - distance;
    }
    try
    { /* Default C++ construction does not initialize FVM_Value PODs. */
        stack->values.reserve(target);
        while (stack->values.size() < target)
        {
            FVM_Value value;
            fvm_value_undefined(&value);
            stack->values.push_back(value);
        }
        while (stack->values.size() > target)
        {
            stack->values.pop_back();
        }
    }
    catch (...)
    {
        return FVM_OUT_OF_MEMORY;
    }
    return FVM_OK;
}


/* Compute and return stack pushvalue. */
FVM_Result fvm_stack_pushvalue(FVM_Stack *stack, int index)
{

    /* Initialization / Инициализация локального состояния. */
    FVM_Value value;
    FVM_Result result = fvm_stack_get(stack, index, &value);
    return result == FVM_OK ? fvm_stack_push(stack, &value) : result;
}


/* Remove stack. */
FVM_Result fvm_stack_remove(FVM_Stack *stack, int index)
{

    /* Initialization / Инициализация локального состояния. */
    size_t position;
    FVM_Result result = stack_position(stack, index, &position);
    if (result != FVM_OK)
    {
        return result;
    }
    const size_t count = stack->values.size();
    stack->values.move(position + 1, count - position - 1, position);
    stack->values.pop_back();
    return FVM_OK;
}


/* Insert stack. */
FVM_Result fvm_stack_insert(FVM_Stack *stack, int index)
{

    /* Initialization / Инициализация локального состояния. */
    size_t position;
    FVM_Result result = stack_position(stack, index, &position);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_Value top = stack->values.back();
    stack->values.move(position, stack->values.size() - position - 1, position + 1);
    stack->values.set(position, top);
    return FVM_OK;
}


/* Compute and return stack replace. */
FVM_Result fvm_stack_replace(FVM_Stack *stack, int index)
{

    /* Initialization / Инициализация локального состояния. */
    size_t position;
    FVM_Result result = stack_position(stack, index, &position);
    if (result != FVM_OK)
    {
        return result;
    }

    /* Computation / Вычисление и обновление состояния. */
    stack->values.set(position, stack->values.back());
    stack->values.pop_back();
    return FVM_OK;
}


/* Compute and return stack pushnumber. */
FVM_Result fvm_stack_pushnumber(FVM_Stack *stack, double number)
{

    /* Initialization / Инициализация локального состояния. */
    FVM_Value value;
    fvm_value_number(&value, number);
    return fvm_stack_push(stack, &value);
}


/* Compute and return stack pushboolean. */
FVM_Result fvm_stack_pushboolean(FVM_Stack *stack, int boolean)
{

    /* Initialization / Инициализация локального состояния. */
    FVM_Value value;
    fvm_value_boolean(&value, boolean);
    return fvm_stack_push(stack, &value);
}


/* Compute and return stack pushundefined. */
FVM_Result fvm_stack_pushundefined(FVM_Stack *stack)
{

    /* Initialization / Инициализация локального состояния. */
    FVM_Value value;
    fvm_value_undefined(&value);
    return fvm_stack_push(stack, &value);
}


/* Compute and return stack pushstring. */
FVM_Result fvm_stack_pushstring(FVM_Stack *stack, const char *text)
{
    return text ? fvm_stack_pushstring_bytes(stack, text, std::strlen(text)) : FVM_INVALID_ARGUMENT;
}


/* Preserve complete counted input through the existing stack contract. */
FVM_Result fvm_stack_pushstring_bytes(FVM_Stack *stack, const char *text, size_t length)
{
    if (!stack || !text)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Value checked;
    FVM_Result validated = fvm_value_string_bytes(&checked, text, length);
    if (validated != FVM_OK)
    {
        return validated;
    }
    if (length == (size_t)-1)
    {
        return FVM_OUT_OF_MEMORY;
    }
    char *copy = new (std::nothrow) char[length + 1];
    if (!copy)
    {
        return FVM_OUT_OF_MEMORY;
    }
    std::memcpy(copy, text, length);
    copy[length] = 0;
    try
    {
        /* [GC:] Register owned bytes and their counted length together; failed insertion leaves
             * caller cleanup active. */
        fvm_context_adopt_string(stack->context, copy, length);
    }
    catch (...)
    {
        delete[] copy;
        return FVM_OUT_OF_MEMORY;
    }

    /* Initialization / Инициализация локального состояния. */
    FVM_Value value;
    fvm_value_string_bytes(&value, copy, length);
    return fvm_stack_push(stack, &value);
}


/* Compute and return stack checknumber. */
FVM_Result fvm_stack_checknumber(FVM_Stack *stack, int index, double *out)
{
    FVM_Value value;
    if (!out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Result result = fvm_stack_get(stack, index, &value);
    if (result != FVM_OK)
    {
        return result;
    }
    if (value.type != FVM_VALUE_NUMBER)
    {
        return FVM_INVALID_ARGUMENT;
    }
    *out = value.number;
    return FVM_OK;
}


/* Compute and return stack checkstring. */
FVM_Result fvm_stack_checkstring(FVM_Stack *stack, int index, const char **out)
{
    FVM_Value value;
    if (!out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Result result = fvm_stack_get(stack, index, &value);
    if (result != FVM_OK)
    {
        return result;
    }
    if (value.type != FVM_VALUE_STRING)
    {
        return FVM_INVALID_ARGUMENT;
    }
    *out = value.string;
    return FVM_OK;
}


/* Return a borrowed string view together with its complete counted length. */
FVM_Result fvm_stack_checkstring_bytes(FVM_Stack *stack, int index, const char **out, size_t *size)
{
    if (!out || !size)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Value value;
    FVM_Result result = fvm_stack_get(stack, index, &value);
    if (result != FVM_OK)
    {
        return result;
    }
    if (value.type != FVM_VALUE_STRING)
    {
        return FVM_INVALID_ARGUMENT;
    }
    *out = value.string;
    *size = fvm_value_string_size(&value);
    return FVM_OK;
}


/* Compute and return stack newtable. */
FVM_Result fvm_stack_newtable(FVM_Stack *stack)
{
    if (!stack)
    {
        return FVM_INVALID_ARGUMENT;
    }

    /* Initialization / Инициализация локального состояния. */
    FVM_Object *object = 0;
    FVM_Result result = fvm_object_create(stack->context, &object);
    if (result != FVM_OK)
    {
        return result;
    }

    /* Initialization / Инициализация локального состояния. */
    FVM_Value value;
    fvm_value_undefined(&value);

    /* Computation / Вычисление и обновление состояния. */
    value.type = FVM_VALUE_OBJECT;
    value.object = object;
    return fvm_stack_push(stack, &value);
}


/* Compute and return stack getfield. */
FVM_Result fvm_stack_getfield(FVM_Stack *stack, int index, const char *name)
{
    return name ? fvm_stack_getfield_bytes(stack, index, name, std::strlen(name)) : FVM_INVALID_ARGUMENT;
}


/* Preserve complete counted input through the existing stack contract. */
FVM_Result fvm_stack_getfield_bytes(FVM_Stack *stack, int index, const char *name, size_t size)
{

    /* Initialization / Инициализация локального состояния. */
    FVM_Value object, value;
    FVM_Result result = fvm_stack_get(stack, index, &object);
    if (result != FVM_OK)
    {
        return result;
    }
    if (object.type != FVM_VALUE_OBJECT || !name)
    {
        return FVM_INVALID_ARGUMENT;
    }
    result = fvm_object_get_bytes(stack->context, object.object, name, size, &value);
    return result == FVM_OK ? fvm_stack_push(stack, &value) : result;
}


/* Compute and return stack setfield. */
FVM_Result fvm_stack_setfield(FVM_Stack *stack, int index, const char *name)
{
    return name ? fvm_stack_setfield_bytes(stack, index, name, std::strlen(name)) : FVM_INVALID_ARGUMENT;
}


/* Preserve complete counted input through the existing stack contract. */
FVM_Result fvm_stack_setfield_bytes(FVM_Stack *stack, int index, const char *name, size_t size)
{

    /* Initialization / Инициализация локального состояния. */
    FVM_Value object;
    FVM_Result result = fvm_stack_get(stack, index, &object);
    if (result != FVM_OK)
    {
        return result;
    }
    if (object.type != FVM_VALUE_OBJECT || !name)
    {
        return FVM_INVALID_ARGUMENT;
    }
    result = fvm_object_set_bytes(stack->context, object.object, name, size, &stack->values.back());
    if (result == FVM_OK)
    {
        stack->values.pop_back();
    }
    return result;
}


/* Compute and return stack getglobal. */
FVM_Result fvm_stack_getglobal(FVM_Stack *stack, const char *name)
{
    return name ? fvm_stack_getglobal_bytes(stack, name, std::strlen(name)) : FVM_INVALID_ARGUMENT;
}


/* Preserve complete counted input through the existing stack contract. */
FVM_Result fvm_stack_getglobal_bytes(FVM_Stack *stack, const char *name, size_t size)
{
    if (!stack || !name)
    {
        return FVM_INVALID_ARGUMENT;
    }

    /* Initialization / Инициализация локального состояния. */
    FVM_Value value;
    FVM_Result result = fvm_get_global_bytes(stack->context, name, size, &value);
    return result == FVM_OK ? fvm_stack_push(stack, &value) : result;
}


/* Compute and return stack setglobal. */
FVM_Result fvm_stack_setglobal(FVM_Stack *stack, const char *name)
{
    return name ? fvm_stack_setglobal_bytes(stack, name, std::strlen(name)) : FVM_INVALID_ARGUMENT;
}


/* Preserve complete counted input through the existing stack contract. */
FVM_Result fvm_stack_setglobal_bytes(FVM_Stack *stack, const char *name, size_t size)
{
    if (!stack || !name || stack->values.empty())
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Result result = fvm_set_global_bytes(stack->context, name, size, &stack->values.back());
    if (result == FVM_OK)
    {
        stack->values.pop_back();
    }
    return result;
}
}
