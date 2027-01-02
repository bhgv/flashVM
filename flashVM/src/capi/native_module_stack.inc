/* Copyright (c) 2027 bhgv
 * [GC:] EN: Negotiate stateful stack exports and invoke them under tracked leases.
 * RU: Согласовать экспорты стека с состоянием и вызывать через учитываемые lease.
 */


/* EN: Return export count from the admitted descriptor.
 * RU: Вернуть число экспортов проверенного дескриптора. */
size_t exports(const FVM_NativeModule &module)
{
    return module.stack_descriptor ? module.stack_descriptor->export_count : module.descriptor->export_count;
}


/* EN: Release state exactly once, while code is still loaded. The hook
 * cannot reenter the VM. Never propagate an extension exception.
 * RU: Освободить состояние один раз до выгрузки кода. Хук не входит в ВМ.
 * Не передавать исключение расширения через ABI. */
void close_state(FVM_NativeModule &module)
{
    if (module.state_open)
    {
        module.state_open = false;
        void *state = module.stack_call.state;
        module.stack_call.state = 0;
        try
        {
            module.stack_descriptor->close_state(state);
        }
        catch (...)
        {
            /* EN/RU: Contract violation by trusted module / нарушение договора модулем. */
        }
    }
}


/* EN: Choose v2 when present; malformed v2 is not downgraded. V1 keeps
 * the old contract. Allocate stable callbacks before opening state.
 * RU: При наличии выбрать v2. Некорректный v2 не заменяется v1.
 * До открытия состояния выделить стабильные записи обработчиков. */
FVM_Result prepare_descriptor(FVM_NativeModule &module)
{
    const FVM_NativeModuleDescriptorV2 *stack = fvm_native_module_platform::stack_descriptor(module.handle);
    if (!stack)
    {
        module.descriptor = fvm_native_module_platform::descriptor(module.handle);
        const FVM_NativeModuleDescriptorV1 *d = module.descriptor;
        if (!d || d->struct_size != sizeof(*d) || d->version != FVM_NATIVE_MODULE_VERSION_1 ||
            (d->export_count && !d->exports))
        {
            return FVM_UNSUPPORTED;
        }
        return fvm_native_api_query_v3(d->api_version,d->core_abi,&module.api);
    }
    if (stack->struct_size != sizeof(*stack) || stack->version != FVM_NATIVE_MODULE_VERSION_2 ||
        (stack->export_count && !stack->exports) || (!!stack->open_state != !!stack->close_state))
    {
        return FVM_UNSUPPORTED;
    }
    FVM_Result ready = fvm_native_api_query_v3(stack->api_version,stack->core_abi,&module.api);
    if (ready != FVM_OK)
    {
        return ready;
    }
    module.stack_descriptor = stack;
    try
    {
        for (size_t i = 0; i < stack->export_count; ++i)
        {
            StackBinding binding = {stack->exports[i].call,&module.stack_call};
            module.bindings.push_back(binding);
        }
        if (stack->open_state)
        {
            ready = stack->open_state(module.stack_call.userdata,&module.stack_call.state);
            module.state_open = ready == FVM_OK;
        }
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
    catch (...)
    {
        return FVM_ERROR;
    }
    return ready;
}


/* [GC:] EN: Create a rooted argument stack under the ordinary native lease.
 * A zero-result callback yields undefined; one result is copied from top.
 * The native dispatcher validates/copies it before guest execution resumes.
 * RU: Создать удерживаемый стек аргументов обычного lease. Нулевой результат
 * означает undefined, один берётся с вершины. Диспетчер проверяет и копирует
 * его до продолжения гостевого исполнения. */
FVM_Result invoke_stack(FVM_Context *context, FVM_Object *, unsigned int argc, const FVM_Value *argv,
                        FVM_Value *out, void *userdata)
{
    StackBinding &binding = *static_cast<StackBinding *>(userdata);
    FVM_Stack *stack = 0;
    FVM_Result result = fvm_stack_create(context,&stack);
    if (result != FVM_OK)
    {
        return result;
    }
    for (unsigned int i = 0; result == FVM_OK && i < argc; ++i)
    {
        result = fvm_stack_push(stack,&argv[i]);
    }
    FVM_Value value;
    fvm_value_undefined(&value);
    if (result == FVM_OK)
    {
        try
        {
            const int count = binding.callback(context,stack,binding.call);
            if (count < 0)
            {
                result = static_cast<FVM_Result>(count);
            }
            else if (count == 1)
            {
                result = fvm_stack_get(stack,-1,&value);
            }
            else if (count != 0)
            {
                result = FVM_ERROR;
            }
        }
        catch (const std::bad_alloc &)
        {
            result = FVM_OUT_OF_MEMORY;
        }
        catch (...)
        {
            result = FVM_ERROR;
        }
    }
    if (result == FVM_OK)
    {
        *out = value;
    }
    fvm_stack_destroy(stack);
    return result;
}
