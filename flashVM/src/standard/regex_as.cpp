/* Copyright (c) 2026 bhgv
 * EN: Match counted strings through the bundled bounded byte-oriented regex engine.
 * RU: Поиск в строках известной длины штатным ограниченным байтовым движком.
 */
#include "regex_as.hpp"
#include "../core/object_root_scope.hpp"
#include "flashvm/property.h"
#include "flashvm/regex.h"
#include <cstring>
#include <new>

namespace
{


/* EN: Admit exactly the metacharacters understood by the byte engine.
 * Reject NUL, unsupported operators, broken escapes and repeated quantifiers.
 * RU: Принять только метасимволы байтового движка. Отклонить NUL,
 * неподдерживаемые операции, незаконченные экранирования и повторные квантификаторы. */
bool valid_pattern(const char *text, size_t size)
{
    bool atom = false;
    for (size_t i = 0; i < size; ++i)
    {
        const unsigned char ch = static_cast<unsigned char>(text[i]);
        if (!ch)
        {
            return false;
        }
        if (ch == '\\')
        {
            if (++i == size || !text[i] || static_cast<unsigned char>(text[i]) >= 128)
            {
                return false;
            }
            atom = true;
        }
        else if (ch == '*' || ch == '+' || ch == '?')
        {
            if (!atom)
            {
                return false;
            }
            atom = false;
        }
        else if (ch == '^' || ch == '$')
        {
            if ((ch == '^' && i != 0) || (ch == '$' && i + 1 != size))
            {
                return false;
            }
            atom = false;
        }
        else if (std::strchr("()[]{}|", ch))
        {
            return false;
        }
        else
        {
            atom = ch < 128;
        }
    }
    return true;
}


/* [GC:] EN: Create one Re retaining a copied, read-only pattern and the shared prototype.
 * RU: Создать Re с копией неизменяемого шаблона и общим прототипом. */
FVM_Result construct(FVM_Context *context, FVM_Object *, unsigned argc, const FVM_Value *args,
    FVM_Value *out, void *prototype)
{
    if (argc != 1 || args[0].type != FVM_VALUE_STRING ||
        !valid_pattern(args[0].string, fvm_value_string_size(args)))
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Object *instance = 0;
    FVM_Result status = fvm_object_create(context, &instance);
    if (status != FVM_OK)
    {
        return status;
    }
    FVM_ObjectRootScope root(context, instance);
    status = fvm_object_set(context, instance, "source", args);
    if (status == FVM_OK)
    {
        status = fvm_object_set_property_flags(context, instance, "source",
            FVM_PROPERTY_READ_ONLY | FVM_PROPERTY_DONT_DELETE, 0);
    }
    if (status == FVM_OK)
    {
        instance->prototype = static_cast<FVM_Object *>(prototype);
        fvm_value_undefined(out);
        out->type = FVM_VALUE_OBJECT;
        out->object = instance;
    }
    return status;
}


/* EN: Search a single counted subject. Resolve text before matching and report budget exhaustion.
 * RU: Искать в одной строке известной длины и сообщить об исчерпании бюджета. */
FVM_Result match(FVM_Context *context, FVM_Object *instance, unsigned argc, const FVM_Value *args,
    int &found, size_t &start, size_t &length)
{
    if (!instance || instance->owner != context || argc != 1 || args[0].type != FVM_VALUE_STRING)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const fvm_detail::map<fvm_detail::string, FVM_Value>::const_iterator source = instance->properties.find("source");
    if (source == instance->properties.end() || source->second.type != FVM_VALUE_STRING)
    {
        return FVM_INVALID_ARGUMENT;
    }
    found = fvm_regex_search(source->second.string, args[0].string, fvm_value_string_size(args), &start, &length);
    return found >= 0 ? FVM_OK : FVM_UNSUPPORTED;
}


/* EN: Tell whether there is a first match. No position or input is retained.
 * RU: Сообщить о наличии совпадения. Позиция и входная строка не удерживаются. */
FVM_Result test(FVM_Context *context, FVM_Object *instance, unsigned argc, const FVM_Value *args,
    FVM_Value *out, void *)
{
    int found;
    size_t start, length;
    const FVM_Result status = match(context, instance, argc, args, found, start, length);
    if (status == FVM_OK)
    {
        fvm_value_boolean(out, found != 0);
    }
    return status;
}


/* [GC:] EN: Return null or a new object with a zero-based byte index and byte length.
 * RU: Вернуть null либо новый объект с байтовым смещением от нуля и длиной в байтах. */
FVM_Result exec(FVM_Context *context, FVM_Object *instance, unsigned argc, const FVM_Value *args,
    FVM_Value *out, void *)
{
    int found;
    size_t start, length;
    FVM_Result status = match(context, instance, argc, args, found, start, length);
    if (status != FVM_OK)
    {
        return status;
    }
    fvm_value_undefined(out);
    out->type = FVM_VALUE_NULL;
    if (!found)
    {
        return FVM_OK;
    }
    FVM_Object *object = 0;
    status = fvm_object_create(context, &object);
    if (status != FVM_OK)
    {
        return status;
    }
    FVM_ObjectRootScope root(context, object);
    FVM_Value value;
    fvm_value_number(&value, static_cast<double>(start));
    status = fvm_object_set(context, object, "index", &value);
    if (status == FVM_OK)
    {
        fvm_value_number(&value, static_cast<double>(length));
        status = fvm_object_set(context, object, "length", &value);
    }
    if (status == FVM_OK)
    {
        out->type = FVM_VALUE_OBJECT;
        out->object = object;
    }
    return status;
}
}


/* EN/RU: See regex_as.hpp / См. regex_as.hpp. */
FVM_Result fvm_re_class(FVM_Context *context, FVM_Object *function_prototype, FVM_Value *out)
{
    FVM_Object *prototype = 0;
    FVM_Result status = fvm_object_create(context, &prototype);
    if (status != FVM_OK)
    {
        return status;
    }
    FVM_ObjectRootScope root(context, prototype);
    status = fvm_object_define_method_rooted(context, prototype, "test", test, 0, 0);
    if (status == FVM_OK)
    {
        status = fvm_object_define_method_rooted(context, prototype, "exec", exec, 0, 0);
    }
    FVM_Object *klass = 0;
    if (status == FVM_OK)
    {
        status = fvm_object_create(context, &klass);
    }
    if (status == FVM_OK)
    {
        FVM_ObjectRootScope keep_class(context, klass);
        FVM_Value value;
        fvm_value_undefined(&value);
        value.type = FVM_VALUE_OBJECT;
        value.object = prototype;
        status = fvm_object_set(context, klass, "prototype", &value);
        if (status == FVM_OK)
        {
            klass->prototype = function_prototype;
            klass->constructable.callback = construct;
            klass->constructable.userdata = prototype;
            klass->constructable.root = prototype;
            value.object = klass;
            *out = value;
        }
    }
    return status;
}
