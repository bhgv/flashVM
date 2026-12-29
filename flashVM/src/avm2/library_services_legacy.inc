/* Copyright (c) 2026 bhgv
 * EN: Construct and call legacy-backed services using AS3 member contracts.
 * RU: Создавать и вызывать общие службы по контрактам членов AS3.
 */

/* [GC:] EN: Share the standard constructor on the owner thread.
 * RU: Вызвать общий конструктор в потоке владельца. */
FVM_Result ServiceOperation::legacy_construct(GlobalNative id, size_t count, const FVM_Value *args, FVM_Value &out)
{
    FVM_Context *context = frame_.script_.context;
    const size_t minimum = id == NativeXmlNode ? 2 : id == NativeNetStream ? 1 : 0;
    const size_t maximum = id == NativeXmlDocument ? 1 : id == NativeXmlSocket ? 2 : minimum;
    if (count < minimum || count > maximum)
    {
        return raise_error(context, NativeArgumentError, "Invalid constructor arguments", FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    FVM_Object *klass = legacy_class(context, id);
    if (!klass || !klass->constructable.callback)
    {
        return raise_error(context, NativeArgumentError, "Service cannot be constructed", 1112);
    }
    FVM_Object *instance = 0;
    const FVM_Result result = fvm_function_construct(context, klass, id == NativeXmlSocket ? 0 : count, args, &instance);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope root(context, instance);
    mark_legacy(*instance, id);
    if (id == NativeNetConnection)
    {
        initialize_net_encoding(*instance);
    }
    out = object(instance);
    if (id == NativeXmlSocket && count == 2 && args[0].type != FVM_VALUE_NULL)
    {
        FVM_Value ignored;
        FVM_AVM1TargetScope origin(context, frame_.script_.root, false);
        const FVM_Result access = check_movie_access(context, false);
        return access == FVM_OK ? fvm_object_call(context, instance, "connect", 2, args, &ignored) : access;
    }
    return FVM_OK;
}


/* [GC:] EN: Invoke a bridged callback with AS3 return and argument conventions.
 * RU: Вызвать общий обработчик с правилами аргументов и результата AS3. */
FVM_Result ServiceOperation::legacy_call(const FVM_Value &receiver, GlobalNative id, bool is_static,
                                         const FVM_Value &name, size_t count, const FVM_Value *args, FVM_Value &out)
{
    FVM_Context *context = frame_.script_.context;
    if (id == NativeFileReference && file_load_member(name) && !file_load_supported(context))
    {
        return raise_error(context, NativeReferenceError, "FileReference member requires SWF 10", FVM_AVM2_SEALED_READ_ERROR);
    }
    const Member *member = find_member(context, id, is_static, name);
    if (!member || !member->method)
    {
        return FVM_NOT_FOUND;
    }
    if (count < member->minimum || count > member->maximum)
    {
        return raise_error(context, NativeArgumentError, "Invalid service method arguments", FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    if (id == NativeSecurity && core_name(name, "showSettings"))
    {
        return security_settings(count, args, out);
    }
    if (id == NativeSecurity && (core_name(name, "allowDomain") || core_name(name, "allowInsecureDomain")))
    {
        return security_domains(core_name(name, "allowInsecureDomain"), count, args, out);
    }
    if (id == NativeAVM1Movie)
    {
        /* Player 9 checks its optional AVM1 interoperability capability before dispatch.
         * Player 9 проверяет доступность особого режима AVM1 до вызова. */
        const unsigned int unavailable = 2014; /* Feature is unavailable for this movie. */
        return raise_error(context, NativeIllegalOperationError, "AVM1Movie interoperability is unavailable", unavailable);
    }
    FVM_Object *target = is_static ? legacy_class(context, id) : receiver.object;
    if (!target)
    {
        return FVM_UNSUPPORTED;
    }
    const char *method = legacy_service_name(id, member->name);
    FVM_Value adjusted;
    if (id == NativeNetStream && (core_name(name, "pause") || core_name(name, "resume") || core_name(name, "togglePause")))
    {
        method = "pause";
        fvm_value_boolean(&adjusted, core_name(name, "pause"));
        args = &adjusted;
        count = core_name(name, "togglePause") ? 0 : 1;
    }
    const FVM_Result result = invoke_legacy(*target, receiver, id, is_static, name, method, count, args, out);
    if (result == FVM_OK && is_static && id == NativeMicrophone && core_name(name, "getEnhancedMicrophone") &&
        out.type == FVM_VALUE_OBJECT && out.object)
    {
        FVM_MicrophoneEnhancedOptions options;
        fvm_avm1_microphone_enhanced_init(&options);
        const FVM_Result available = fvm_avm1_microphone_enhanced_read(context, out.object, &options);
        if (available == FVM_NOT_FOUND)
        {
            out = object(0);
        }
        else if (available != FVM_OK)
        {
            return available;
        }
    }
    if (result == FVM_OK && is_static && out.type == FVM_VALUE_OBJECT && out.object &&
        (id == NativeCamera || id == NativeMicrophone || id == NativeSharedObject))
    {
        mark_legacy(*out.object, id);
    }
    if (result == FVM_OK && id == NativeSharedObject && core_name(name, "flush") &&
        out.type == FVM_VALUE_BOOLEAN)
    {
        if (!out.boolean)
        {
            return raise_error(context, NativeError, "SharedObject persistence is unavailable", 2130);
        }
        return fvm_value_string(&out, "flushed");
    }
    return result;
}
