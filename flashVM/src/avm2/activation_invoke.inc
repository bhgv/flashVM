/* Copyright (c) 2027 bhgv
 * [GC:] EN: Construct a rooted activation for a method entry or an inline continuation.
 * RU: Создавать удерживаемый кадр для входа в метод или встроенного продолжения.
 */


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::invoke(Script &script, size_t index, const FVM_Value &receiver, size_t count,
                             const FVM_Value *args, size_t available, unsigned int depth, FVM_Value &out,
                             const FVM_Value *outer, FVM_Object *active, const InlineContinuation *resume)
{
    if (depth >= FVM_AVM1_MAX_SCRIPT_DEPTH || receiver.type == FVM_VALUE_NULL ||
        receiver.type == FVM_VALUE_UNDEFINED)
    {
        return FVM_ERROR;
    }
    Method &method = script.movie.methods[index];
    size_t outer_count = method.outer;
    fvm_detail::vector<FVM_Value> alternate;
    if (method.klass != FVM_AVM2_NO_CLASS)
    {
        // EN: Flex can overstate the initial scope depth of methods with an activation.
        // RU: Flex может завышать начальную глубину области в методах с активацией.
        size_t captured = script.movie.classes[method.klass].scope.size();
        if (!outer)
        {
            outer = class_method_scope(script.movie, index, receiver, alternate, captured);
        }
        if (!captured)
        {
            return FVM_ERROR;
        }
        if (outer_count > captured)
        {
            outer_count = captured;
        }
    }
    const bool wrong_count = count < method.required ||
        (!method.rest && !method.arguments_object && count > method.parameter_count);
    if (wrong_count && !unchecked_function_arity(script.movie, method))
    {
        return raise_error(script.context, NativeArgumentError, "Argument count mismatch", FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    if (method.outer_required > outer_count || (!outer && outer_count > 1))
    {
        return FVM_ERROR;
    }
    const size_t slots = method.locals + method.stack + method.scopes;
    if (script.movie.state_bytes > available || sizeof(Activation) > available - script.movie.state_bytes ||
        slots > (available - script.movie.state_bytes - sizeof(Activation)) / sizeof(FVM_Value))
    {
        return FVM_OUT_OF_MEMORY;
    }
    available -= sizeof(Activation) + slots * sizeof(FVM_Value);
    const FVM_Value *enclosing = outer_count ? (outer ? outer : &script.global()) : 0;
    MovieSecurityScope security(*script.context, script.movie.resource);
    Activation activation(script, method, enclosing, outer_count, available, depth);
    if (active && active->resource_result_valid && active->resource_result.type == FVM_VALUE_STRING)
    {
        activation.default_xml_uri_ = fvm_detail::string(active->resource_result.string,
            fvm_value_string_size(&active->resource_result));
    }
    activation.initial_receiver_ = receiver.type == FVM_VALUE_OBJECT ? receiver.object : 0;
    if (resume)
    {
        /* [GC:] EN: Restore the scope established by the executed prologue.
         * RU: Восстановить область видимости, созданную исполненным прологом. */
        for (size_t i = 0; i < method.locals; ++i)
        {
            activation.store_local(i, resume->locals[i]);
        }
        for (size_t i = 0; i < resume->operand_count; ++i)
        {
            activation.stack_.push_back(resume->operands[i]);
        }
        activation.scopes_.push_back(receiver);
    }
    else
    {
        activation.store_local(0, receiver);
        for (size_t i = 0; i < method.parameter_count; ++i)
        {
            const Parameter &parameter = script.movie.parameters[method.parameters + i];
            FVM_Value local = i < count ? args[i] : parameter.initial;
            /* [GC:] EN: Keep the pre-coercion operand rooted across any nested guest
             * call. Publish the result after coercion, not through an untracked alias.
             * RU: Удержать аргумент до преобразования при вложенном вызове.
             * Опубликовать результат после преобразования, без необёрнутой записи. */
            activation.store_local(i + 1, local);
            FVM_Result result = FVM_OK;
            if (i >= count && parameter.namespace_initial)
            {
                result = namespace_constant(script.context, local);
                if (result == FVM_OK)
                {
                    activation.store_local(i + 1, local);
                }
            }
            if (result == FVM_OK)
            {
                result = activation.coerce_operand(local, parameter.type, parameter.klass);
            }
            if (result != FVM_OK)
            {
                return result;
            }
            activation.store_local(i + 1, local);
        }
        if (method.arguments_object)
        {
            const FVM_Result result = activation.make_arguments(count, args, active);
            if (result != FVM_OK)
            {
                return result;
            }
        }
        else if (method.rest)
        {
            const size_t extra = count > method.parameter_count ? count - method.parameter_count : 0;
            const size_t slot = 1 + method.parameter_count;
            FVM_Value rest;
            const FVM_Result result = activation.copy_arguments(extra, extra ? args + method.parameter_count : 0, rest);
            if (result != FVM_OK)
            {
                return result;
            }
            activation.store_local(slot, rest);
        }
    }
    activation.local_roots_.publish(activation.locals_.references());
    activation.operand_roots_.publish(activation.stack_.references());
    activation.scope_roots_.publish(activation.scopes_.references());
    activation.enum_roots_.publish(activation.enumeration_roots_.references());
    if (!resume && fvm_sampler_active(*script.context) && method.invocations != static_cast<unsigned long>(-1))
    {
        ++method.invocations;
    }
    if (!resume && script.context->avm2_trace_level)
    {
        const FVM_Result result = trace_service_entry(script, method, available, depth + 1);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    FVM_SamplerFrame sampled(script.context, method.name);
    return activation.run(out, static_cast<unsigned int>(count), args, resume);
}
