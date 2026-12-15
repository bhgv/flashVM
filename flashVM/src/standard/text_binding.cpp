/* Copyright (c) 2026 bhgv
 * EN: Locate the native field and synchronize AVM1 text variables.
 * RU: Находить нативное поле и синхронизировать текстовые переменные AVM1.
 */
#include "text_binding.hpp"
#include "text_edit.hpp"
#include "movieclip_state.hpp"
#include "movieclip_storage.hpp"
#include "../core/native_call_guard.hpp"
#include <cstring>

namespace
{
using namespace fvm_movieclip_storage;


/* EN: Keep a field's synchronization guarded through getter and setter callbacks.
 * RU: Защитить синхронизацию поля на время выполнения геттеров и сеттеров. */
class Binding
{
    FVM_Object *field_; /* Borrowed field held by the native call barrier. */
    const fvm_detail::string marker_; /* Owned key allows cleanup without allocating. */

  public:

    /* [GC:] EN: Publish the transient recursion marker. / RU: Установить временный маркер рекурсии. */
    explicit Binding(FVM_Object *field) : field_(field), marker_("_text_syncing")
    {
        field_->properties[marker_] = number(1);
    }

    /* EN: Clear the marker even after callback failure. / RU: Снять маркер даже при ошибке вызова. */
    ~Binding()
    {
        field_->properties.erase(marker_);
    }
};


/* EN: Inspect the stored binding without allocating on the ordinary unbound path.
 * RU: Прочитать привязку без выделения памяти у обычного непривязанного поля. */
const FVM_Value *bound_variable(const FVM_Object *field)
{
    const char name[] = "variable";
    for (Properties::const_iterator i = field->properties.begin(); i != field->properties.end(); ++i)
    {
        if (i->first.size() == sizeof(name) - 1 && !std::memcmp(i->first.data(), name, sizeof(name) - 1))
        {
            return i->second.type == FVM_VALUE_STRING && fvm_value_string_size(&i->second) ? &i->second : 0;
        }
    }
    return 0;
}


/* [GC:] EN: Resolve an attached field's named variable and choose its text mode.
 * RU: Найти переменную прикреплённого поля и выбрать режим текста. */
FVM_Result binding(FVM_Context *context, FVM_Object *field, const FVM_Value &variable, FVM_Object *&target,
    fvm_detail::string &key, const char *&property)
{
    FVM_Object *wrapper = 0;
    if (private_object(field, "_text_owner", wrapper) != FVM_OK || fvm_movieclip_text_field(wrapper) != field)
    {
        return FVM_OK;
    }
    target = parent(wrapper);
    if (!target)
    {
        return FVM_OK;
    }
    const char *bytes = variable.string;
    const size_t size = fvm_value_string_size(&variable);
    size_t split = size;
    for (size_t i = size; i; --i)
    {
        const char byte = bytes[i - 1];
        if (byte == ':' || byte == '.' || byte == '/')
        {
            split = i - 1;
            break;
        }
    }
    const size_t first = split == size ? 0 : split + 1;
    if (first == size || std::memchr(bytes, 0, size))
    {
        target = 0;
        return FVM_OK;
    }
    if (split != size)
    {
        FVM_Value path;
        const size_t prefix = split == 0 && bytes[0] == '/' ? 1 : split;
        const FVM_Result result = fvm_value_string_bytes(&path, bytes, prefix);
        if (result != FVM_OK)
        {
            return result;
        }
        FVM_Object *resolved = 0;
        const FVM_Result located = fvm_movieclip_resolve_path(context, target, path, &resolved);
        if (located != FVM_OK && located != FVM_NOT_FOUND)
        {
            return located;
        }
        target = resolved;
    }
    key = fvm_detail::string(bytes + first, size - first);
    const Properties::const_iterator html = field->properties.find("html");
    property = html != field->properties.end() && html->second.type == FVM_VALUE_BOOLEAN &&
        html->second.boolean ? "htmlText" : "text";
    return FVM_OK;
}


/* [GC:] EN: Use native owner-local properties with one checked direction per call.
 * RU: Использовать свойства контекста в одном проверенном направлении за вызов. */
FVM_Result sync(FVM_Context *context, FVM_Object *field, bool push)
{
    const FVM_Value *variable = field ? bound_variable(field) : 0;
    if (!variable || field->properties.find("_text_syncing") != field->properties.end() ||
        field->properties.find("_text_owner") == field->properties.end())
    {
        return FVM_OK;
    }
    FVM_NativeCallGuard native(context);
    Binding guard(field);
    FVM_Object *target = 0;
    fvm_detail::string key;
    const char *property = "text";
    FVM_Result result = binding(context, field, *variable, target, key, property);
    if (result != FVM_OK || !target)
    {
        return result;
    }
    FVM_Value external, internal;
    fvm_value_undefined(&external);
    result = push ? FVM_OK : fvm_object_get(context, target, key.c_str(), &external);
    if (result == FVM_OK)
    {
        result = fvm_object_get(context, field, property, &internal);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    if (push || external.type == FVM_VALUE_UNDEFINED)
    {
        return fvm_object_set(context, target, key.c_str(), &internal);
    }
    FVM_Value text;
    result = fvm_exec_to_string(context, &external, &text);
    if (result != FVM_OK)
    {
        return result;
    }
    const size_t size = fvm_value_string_size(&text);
    if (internal.type == FVM_VALUE_STRING && size == fvm_value_string_size(&internal) &&
        !std::memcmp(text.string, internal.string, size))
    {
        return FVM_OK;
    }
    return fvm_object_set(context, field, property, &text);
}
}


/* [GC:] EN/RU: See text_binding.hpp. / См. text_binding.hpp. */
FVM_Result fvm_textfield_pull(FVM_Context *context, FVM_Object *field)
{
    return sync(context, field, false);
}


/* [GC:] EN/RU: See text_binding.hpp. / См. text_binding.hpp. */
FVM_Result fvm_textfield_push(FVM_Context *context, FVM_Object *field)
{
    return sync(context, field, true);
}


/* [GC:] EN/RU: See text_edit.hpp. / См. text_edit.hpp. */
FVM_Object *fvm_movieclip_text_field(FVM_Object *clip)
{
    FVM_Object *data = 0;
    FVM_Object *field = 0;
    return state(clip, data) == FVM_OK && private_object(data, "text_field", field) == FVM_OK &&
        field && field->resource_kind == FVM_RESOURCE_TEXT_FIELD ? field : 0;
}
