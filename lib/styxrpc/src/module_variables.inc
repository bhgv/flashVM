/* Copyright (c) 2026 bhgv
 * EN: Dispatch scalar owner callbacks with an exact typed VFS encoding.
 * RU: Обслуживать скалярные колбэки владельца с точной типизированной записью VFS.
 */


/* EN: Translate the available callbacks into file mode bits, or reject a mixed descriptor.
 * RU: Преобразовать доступные колбэки в биты режима либо отвергнуть смешанный дескриптор. */
static unsigned variable_mode(const StyxRpcModuleVariable *variable)
{
    const StyxRpcModuleValue *typed = &variable->typed;
    if (!typed->kind)
    {
        return typed->load || typed->store ? 0 :
            (variable->value.load ? 0444 : 0) | (variable->value.store ? 0222 : 0);
    }
    if (!styxrpc_module_ref_value_size(typed->kind) || variable->value.load || variable->value.store)
    {
        return 0;
    }
    return (typed->load ? 0444 : 0) | (typed->store ? 0222 : 0);
}


/* EN: Read the complete value at zero. For big/string validate before copying into bytes.
 * RU: Прочитать целое значение с нуля. Проверить big/string до копирования в bytes. */
static int variable_read(const StyxRpcModuleVariable *variable, uint64_t offset,
    void *bytes, size_t capacity, size_t *used)
{
    const StyxRpcModuleValue *typed = &variable->typed;
    if (!typed->kind)
    {
        *used = capacity;
        return styxintvariableread(&variable->value, offset, bytes, used);
    }
    unsigned char value[STYXRPC_MODULE_REF_STRING_SIZE];
    size_t available = styxrpc_module_ref_value_size(typed->kind);
    size_t minimum = typed->kind == STYXRPC_MODULE_REF_STRING ? STYXRPC_MODULE_REF_STRING_HEADER : available;
    size_t length = 0;
    if (offset || capacity < minimum || !typed->load(typed->context, value, available, &length) ||
        length > available || length > capacity || !styxrpc_module_ref_value_valid(typed->kind, value, length))
    {
        return 0;
    }
    memcpy(bytes, value, length);
    *used = length;
    return 1;
}


/* EN: Replace one complete value at zero. Invalid bytes never reach the owner callback.
 * RU: Заменить целое значение с нуля. Некорректные байты не попадают в колбэк владельца. */
static int variable_write(const StyxRpcModuleVariable *variable, uint64_t offset,
    const void *bytes, size_t size)
{
    const StyxRpcModuleValue *typed = &variable->typed;
    if (!typed->kind)
    {
        return styxintvariablewrite(&variable->value, offset, bytes, size);
    }
    return !offset && styxrpc_module_ref_value_valid(typed->kind, bytes, size) &&
        typed->store(typed->context, bytes, size);
}
