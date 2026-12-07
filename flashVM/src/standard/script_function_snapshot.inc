/* Copyright (c) 2026 bhgv
 * EN: Read private AVM1 function metadata for invocation and detached workers.
 * RU: Считать внутренние данные функции AVM1 для вызова и отделённого потока.
 */
/* EN: Decode c as one hex digit, returning -1 for any other byte.
 * RU: Прочитать c как цифру hex, для остальных байтов вернуть -1. */
int hex(unsigned char c)
{
    return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : -1;
}


/* [GC:] EN: Copy code and call metadata from fn. Closure and base_clip remain
 * borrowed VM values. Do not retain them in detached snapshots.
 * RU: Скопировать код и метаданные вызова из fn. Closure и base_clip заимствуются
 * у VM. Не удерживать их в отделённых снимках. */
FVM_Result read_script(FVM_Context *c, FVM_Object *fn, FVM_ScriptFunction &body,
    FVM_Value &closure, FVM_Value &base_clip)
{
    if (!fn || fn->resource_kind != SCRIPT_FUNCTION || !fn->resource_result_valid ||
        fn->resource_result.type != FVM_VALUE_OBJECT)
    {
        return FVM_INVALID_ARGUMENT;
    }

    /* Initialization / Инициализация локального состояния. */
    FVM_Object *data = fn->resource_result.object;
    FVM_Value code, params, constants;
    FVM_Result r = fvm_object_get(c, data, "code", &code);
    if (r != FVM_OK)
    {
        return r;
    }
    r = fvm_object_get(c, data, "parameters", &params);
    if (r != FVM_OK)
    {
        return r;
    }
    r = fvm_object_get(c, data, "constants", &constants);
    if (r != FVM_OK)
    {
        return r;
    }
    r = fvm_object_get(c, data, "closure", &closure);
    if (r != FVM_OK)
    {
        return r;
    }
    r = fvm_object_get(c, data, "base_clip", &base_clip);
    if (r != FVM_OK)
    {
        return r;
    }
    if (base_clip.type != FVM_VALUE_UNDEFINED && base_clip.type != FVM_VALUE_NULL &&
        (base_clip.type != FVM_VALUE_OBJECT || !base_clip.object || base_clip.object->owner != c ||
         base_clip.object->resource_kind != FVM_RESOURCE_MOVIECLIP))
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (code.type != FVM_VALUE_STRING || params.type != FVM_VALUE_OBJECT || constants.type != FVM_VALUE_OBJECT)
    {
        return FVM_INVALID_ARGUMENT;
    }
    size_t bytes = fvm_string_size(code);
    if (bytes % FVM_AVM1_HEX_DIGITS_PER_BYTE || bytes > FVM_AVM1_MAX_HEX_BODY_BYTES)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (c->swf_loaded && c->swf_info.version <= FVM_SWF_VERSION_5)
    {
        /* EN: Older graphs omit this field and use the existing call scope.
         * RU: Старые графы без этого поля сохраняют прежнюю область вызова. */
        fvm_detail::map<fvm_detail::string, FVM_Value>::const_iterator origin =
            data->properties.find("defined_by_action");
        body.defined_by_action = origin != data->properties.end() && origin->second.type == FVM_VALUE_BOOLEAN &&
                                 origin->second.boolean;
    }
    for (size_t i = 0; i < bytes; i += FVM_AVM1_HEX_DIGITS_PER_BYTE)
    {
        int high = hex((unsigned char)code.string[i]), low = hex((unsigned char)code.string[i + 1]);
        if (high < 0 || low < 0)
        {
            return FVM_INVALID_ARGUMENT;
        }
        body.body.push_back((unsigned char)(high * 16 + low));
    }
    FVM_Value length;
    r = fvm_object_get(c, params.object, "length", &length);
    if (r != FVM_OK)
    {
        return r;
    }
    if (length.type != FVM_VALUE_NUMBER || !(length.number >= 0 && length.number <= FVM_AVM1_MAX_CALL_ARGUMENTS) ||
        length.number != std::floor(length.number))
    {
        return FVM_INVALID_ARGUMENT;
    }
    for (unsigned int i = 0; i < (unsigned int)length.number; ++i)
    {
        FVM_Value v;
        r = fvm_table_get_index(c, params.object, i, &v);
        if (r != FVM_OK)
        {
            return r;
        }
        if (v.type != FVM_VALUE_STRING)
        {
            return FVM_INVALID_ARGUMENT;
        }

        fvm_detail::string key;
        r = fvm_property_key(v.string, fvm_string_size(v), key);
        if (r != FVM_OK)
        {
            return r;
        }
        body.parameters.push_back(key);
    }
    r = fvm_object_get(c, constants.object, "length", &length);
    if (r != FVM_OK)
    {
        return r;
    }
    if (length.type != FVM_VALUE_NUMBER || !(length.number >= 0 && length.number <= FVM_AVM1_MAX_CALL_ARGUMENTS) ||
        length.number != std::floor(length.number))
    {
        return FVM_INVALID_ARGUMENT;
    }
    for (unsigned int i = 0; i < (unsigned int)length.number; ++i)
    {
        FVM_Value v;
        r = fvm_table_get_index(c, constants.object, i, &v);
        if (r != FVM_OK)
        {
            return r;
        }
        if (v.type != FVM_VALUE_STRING)
        {
            return FVM_INVALID_ARGUMENT;
        }
        body.constants.push_back(fvm_detail::string(v.string, fvm_string_size(v)));
    }
    FVM_Value kind;
    r = fvm_object_get(c, data, "function2", &kind);
    if (r != FVM_OK)
    {
        return r;
    }
    if (kind.type == FVM_VALUE_BOOLEAN && kind.boolean)
    {
        FVM_Value count, flags, registers, register_length;
        r = fvm_object_get(c, data, "register_count", &count);
        if (r == FVM_OK)
        {
            r = fvm_object_get(c, data, "flags", &flags);
        }
        if (r == FVM_OK)
        {
            r = fvm_object_get(c, data, "parameter_registers", &registers);
        }
        if (r != FVM_OK)
        {
            return r;
        }
        if (count.type != FVM_VALUE_NUMBER || count.number < 0 || count.number > FVM_AVM1_MAX_REGISTER_INDEX ||
            count.number != std::floor(count.number) || flags.type != FVM_VALUE_NUMBER || flags.number < 0 ||
            flags.number > FVM_AVM1_F2_VALID_FLAGS || flags.number != std::floor(flags.number) ||
            registers.type != FVM_VALUE_OBJECT)
        {
            return FVM_INVALID_ARGUMENT;
        }
        r = fvm_object_get(c, registers.object, "length", &register_length);
        if (r != FVM_OK)
        {
            return r;
        }
        if (register_length.type != FVM_VALUE_NUMBER || register_length.number != body.parameters.size())
        {
            return FVM_INVALID_ARGUMENT;
        }
        body.function2 = true;
        body.register_count = (unsigned int)count.number;
        body.flags = (unsigned int)flags.number;
        unsigned int preload = 0;
        const unsigned int bits[] = {FVM_AVM1_F2_PRELOAD_THIS,
                                     FVM_AVM1_F2_PRELOAD_ARGUMENTS,
                                     FVM_AVM1_F2_PRELOAD_SUPER,
                                     FVM_AVM1_F2_PRELOAD_ROOT,
                                     FVM_AVM1_F2_PRELOAD_PARENT,
                                     FVM_AVM1_F2_PRELOAD_GLOBAL};
        for (unsigned int i = 0; i < FVM_AVM1_PRELOAD_COUNT; ++i)
        {
            if (body.flags & bits[i])
            {
                ++preload;
            }
        }
        if (!fvm_function2_flags_valid(body.flags) || (!c->swf_loaded && preload > body.register_count))
        {
            return FVM_INVALID_ARGUMENT;
        }
        for (size_t i = 0; i < body.parameters.size(); ++i)
        {
            FVM_Value reg;
            r = fvm_table_get_index(c, registers.object, (unsigned long)i, &reg);
            if (r != FVM_OK)
            {
                return r;
            }
            if (reg.type != FVM_VALUE_NUMBER || reg.number < 0 ||
                reg.number > (c->swf_loaded ? FVM_AVM1_MAX_REGISTER_INDEX : body.register_count) ||
                reg.number != std::floor(reg.number))
            {
                return FVM_INVALID_ARGUMENT;
            }
            body.parameter_registers.push_back((unsigned int)reg.number);
        }
    }
    FVM_Value name;
    r = fvm_object_get(c, data, "name", &name);
    if (r != FVM_OK)
    {
        return r;
    }
    if (name.type == FVM_VALUE_STRING)
    {
        r = fvm_property_key(name.string, fvm_string_size(name), body.name);
        if (r != FVM_OK)
        {
            return r;
        }
    }
    return FVM_OK;
}
