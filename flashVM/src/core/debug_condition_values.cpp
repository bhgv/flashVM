/* Copyright (c) 2026 bhgv
 * EN: Read raw breakpoint operands without invoking guest code.
 * RU: Читать данные для условий точек без вызова кода гостя.
 */
#include "debug_condition.hpp"
#include "crash_internal.hpp"
#include "property_lookup.hpp"
#include "../avm2/debug_values.hpp"
#include "../avm1/display_property_ids.h"
#include "../capi/variable_refs.hpp"
#include "../standard/movieclip_state.hpp"
#include "flashvm/source_debug.h"
#include <cstring>
#include <limits>

namespace
{


/* EN: Read selected immutable projections of native MovieClip state.
 * RU: Прочитать выбранные поля нативного состояния MovieClip. */
bool clip_field(FVM_Context *context, FVM_Object *object, const fvm_detail::string &name, FVM_Value &value)
{
    static const char *const names[] = {"_x", "_y", "_xscale", "_yscale", "_currentframe",
        "_totalframes", "_alpha", "_visible", "_width", "_height", "_rotation"};
    for (unsigned i = 0; i < sizeof(names) / sizeof(*names); ++i)
    {
        if (name == names[i])
        {
            return fvm_movieclip_get_action_property(context, object, i, &value) == FVM_OK;
        }
    }
    return false;
}


/* EN: Distinguish an unavailable existing member from an absent binding.
 * RU: Отличать недоступное существующее поле от отсутствующего имени. */
enum Lookup
{
    Absent, /* The next visible scope may supply this name. */
    Data,   /* A rooted raw value was found. */
    Opaque  /* An accessor or method shadows data from outer scopes. */
};


/* [GC:] EN: Borrow data from a rooted object or its prototypes without calling service hooks.
 * RU: Заимствовать данные объекта и его прототипов без вызова обработчиков. */
Lookup field(FVM_Context *context, FVM_Object *object, const fvm_detail::string &name, FVM_Value &value)
{
    if (object && object->owner == context && context->crash.active && context->crash.active->embedded_source)
    {
        const FVM_Result declared = fvm_avm2::debug_declared_field(*object, name.data(), name.size(), value);
        if (declared != FVM_NOT_FOUND)
        {
            return declared == FVM_OK ? Data : Opaque;
        }
    }
    size_t depth = 0;
    for (FVM_Object *owner = object; owner && owner->owner == context && depth < 256; owner = owner->prototype, ++depth)
    {
        const fvm_detail::map<fvm_detail::string, FVM_Value>::const_iterator present =
            fvm_property_find(context, owner->properties, name);
        if (present != owner->properties.end())
        {
            value = present->second;
            return Data;
        }
        if (owner == object && clip_field(context, owner, name, value))
        {
            return Data;
        }
        if (fvm_property_find(context, owner->accessors, name) != owner->accessors.end() ||
            fvm_property_find(context, owner->methods, name) != owner->methods.end())
        {
            return Opaque;
        }
    }
    return depth == 256 ? Opaque : Absent;
}


/* [GC:] EN: Read existing indexed data, including an explicit undefined entry.
 * RU: Прочитать существующий элемент, включая явно записанный undefined. */
bool element(FVM_Object *object, const char *digits, size_t count, FVM_Value &value)
{
    unsigned long index = 0;
    for (size_t i = 0; i < count; ++i)
    {
        const unsigned digit = static_cast<unsigned>(digits[i] - '0');
        if (index > (std::numeric_limits<unsigned long>::max() - digit) / 10)
        {
            return false;
        }
        index = index * 10 + digit;
    }
    const fvm_detail::map<unsigned long, FVM_Value>::const_iterator found = object->indexed.find(index);
    if (found == object->indexed.end())
    {
        return false;
    }
    value = found->second;
    return true;
}


/* [GC:] EN: Borrow current register and named bindings before looking in target/global data.
 * RU: Прочитать регистры и именованные привязки до поиска данных клипа и глобальных данных. */
bool root(FVM_Context *context, const fvm_detail::string &name, FVM_Value &value)
{
    FVM_CrashActivation *frame = context->crash.active;
    const bool abc = frame && frame->embedded_source;
    if (abc && name == "this")
    {
        if (!frame->registers || !frame->register_count)
        {
            return false;
        }
        value = frame->registers[0];
        return true;
    }
    FVM_Object *target = context->avm1_target_clip ? context->avm1_target_clip :
        context->avm1_base_clip ? context->avm1_base_clip : context->swf_root;
    if (!abc && (name == "this" || name == "_root" || name == "_global"))
    {
        FVM_Object *owner = target;
        if (name == "this" && context->script_this)
        {
            owner = context->script_this;
        }
        else if (name == "_global")
        {
            owner = context->global;
        }
        else if (name == "_root")
        {
            owner = context->swf_root;
        }
        if (!owner)
        {
            return false;
        }
        fvm_value_undefined(&value);
        value.type = FVM_VALUE_OBJECT;
        value.object = owner;
        return true;
    }
    if (frame && frame->registers)
    {
        const unsigned int limit = abc ? frame->embedded_register_limit : frame->register_count;
        for (unsigned i = 1; i < limit; ++i)
        {
            const char *label = 0;
            size_t length = 0;
            bool indirect = false;
            const FVM_Result named = frame->embedded_register ?
                frame->embedded_register(frame->source_data, context->debug_offset, i, &label, &length, &indirect) :
                fvm_debug_register_name(context, frame->source, frame->source_size, context->debug_offset,
                                        i, &label, &length);
            if (named == FVM_OK && length == name.size() && !std::memcmp(label, name.data(), length))
            {
                if (indirect)
                {
                    return fvm_peek_variable_ref(frame->registers[i], &value);
                }
                value = frame->registers[i];
                return true;
            }
        }
        if (frame->function && frame->function->function2)
        {
            for (size_t i = 0; i < frame->function->parameters.size(); ++i)
            {
                const unsigned reg = frame->function->parameter_registers[i];
                if (reg && reg < frame->register_count && frame->function->parameters[i] == name)
                {
                    value = frame->registers[reg];
                    return true;
                }
            }
        }
    }
    if (abc)
    {
        return false;
    }
    Lookup found = frame ? field(context, frame->activation, name, value) : Absent;
    for (size_t i = context->lexical_scopes.size(); found == Absent && i; --i)
    {
        if (!frame || context->lexical_scopes[i - 1] != frame->activation)
        {
            found = field(context, context->lexical_scopes[i - 1], name, value);
        }
    }
    if (found == Absent)
    {
        found = field(context, target, name, value);
    }
    if (found == Absent)
    {
        found = field(context, context->global, name, value);
    }
    if (found == Absent && target && name == "target")
    {
        fvm_value_undefined(&value);
        value.type = FVM_VALUE_OBJECT;
        value.object = target;
        found = Data;
    }
    return found == Data;
}
} // namespace


/* [GC:] EN: Resolve one validated path while the caller owns the rooted activation.
 * RU: Разрешить проверенный путь при удерживаемой активации владельца. */
bool fvm_debug_condition_path(FVM_Context *context, const fvm_detail::string &path, const FVM_Value *returned,
    FVM_Value &value)
{
    size_t cursor = 0;
    while (cursor < path.size() && path[cursor] != '.' && path[cursor] != '[')
    {
        ++cursor;
    }
    if (returned)
    {
        value = *returned;
    }
    else if (!root(context, fvm_detail::string(path.data(), cursor), value))
    {
        return false;
    }
    while (cursor < path.size())
    {
        if (value.type != FVM_VALUE_OBJECT || !value.object || value.object->owner != context)
        {
            return false;
        }
        const char separator = path[cursor++];
        const size_t start = cursor;
        if (separator == '[')
        {
            while (cursor < path.size() && path[cursor] != ']')
            {
                ++cursor;
            }
            if (!element(value.object, path.data() + start, cursor - start, value))
            {
                return false;
            }
            ++cursor;
        }
        else
        {
            while (cursor < path.size() && path[cursor] != '.' && path[cursor] != '[')
            {
                ++cursor;
            }
            if (field(context, value.object, fvm_detail::string(path.data() + start, cursor - start), value) != Data)
            {
                return false;
            }
        }
    }
    return true;
}
