/* Copyright (c) 2026 bhgv
 * EN: AVM1 LoadVars construction, form encoding, decoding and GET submission.
 * RU: Конструктор LoadVars, кодирование и разбор форм и отправка GET для AVM1.
 */
#include "data_internal.hpp"
#include "../movieclip_storage.hpp"
#include "../xml/xml_internal.hpp"
#include "../url_encoding.hpp"
#include "../../core/native_call_guard.hpp"
#include "../../core/string_internal.hpp"
#include "flashvm/avm1.h"
#include "flashvm/avm1_data.h"
#include "flashvm/property.h"
#include <cstring>
#include <new>

namespace
{


/* EN: Append counted bytes within the supported form/request size.
 * RU: Добавить байты заданной длины в пределах размера формы или запроса. */
FVM_Result append(fvm_detail::vector<char> &bytes, const char *input, size_t size)
{
    if (size > FVM_DATA_MAX_BYTES - bytes.size())
    {
        return FVM_UNSUPPORTED;
    }
    for (size_t i = 0; i < size; ++i)
    {
        bytes.push_back(input[i]);
    }
    return FVM_OK;
}


/* EN: Distinguish an installed display-list name from an ActionScript variable alias.
 * RU: Отличить имя элемента списка отображения от ссылки в переменной ActionScript. */
bool display_binding(FVM_Object *clip, const fvm_detail::string &key, FVM_Object *value)
{
    FVM_Value name;
    return value->resource_kind == FVM_RESOURCE_MOVIECLIP && fvm_movieclip_storage::parent(value) == clip &&
        fvm_movieclip_storage::field(value, "_name", name) == FVM_OK && name.type == FVM_VALUE_STRING &&
        fvm_string_size(name) == key.size() && !std::memcmp(name.string, key.data(), key.size());
}


/* [GC:] EN: Return a VM-owned copy of the encoded bytes.
 * RU: Вернуть копию закодированных байтов, принадлежащую VM. */
FVM_Result publish(FVM_Context *context, const fvm_detail::vector<char> &bytes, FVM_Value *out)
{
    const FVM_Result result = fvm_value_string_bytes(out, bytes.empty() ? "" : bytes.begin(), bytes.size());
    return fvm_native_result(context, result, out);
}


/* [GC:] EN: Convert value to the AVM1 URL encoding and append it to bytes.
 * RU: Преобразовать value в кодировку URL AVM1 и добавить к bytes. */
FVM_Result field(FVM_Context *context, const FVM_Value &value, fvm_detail::vector<char> &bytes, bool timeline)
{
    FVM_Value encoded;
    const FVM_Result result = timeline ? fvm_form_escape(context, value, &encoded) :
        fvm_builtin_escape(context, 0, 1, &value, &encoded, 0);
    return result == FVM_OK ? append(bytes, encoded.string, fvm_string_size(encoded)) : result;
}


/* [GC:] EN: Encode enumerable own data fields from a stable snapshot of self.
 * RU: Кодировать собственные перечисляемые поля из снимка self. */
FVM_Result encode_form(FVM_Context *context, FVM_Object *self, FVM_Value *out, bool timeline)
{
    if (!self || self->owner != context)
    {
        return FVM_OK;
    }
    typedef fvm_detail::map<fvm_detail::string, unsigned int> Attributes; /* Snapshot of own property flags. */
    const fvm_xml::Properties values = self->properties;
    const Attributes attributes = self->attributes;
    fvm_detail::vector<char> bytes;
    FVM_ExecutionWorkScope work(context);
    for (fvm_xml::Properties::const_iterator i = values.begin(); i != values.end(); ++i)
    {
        const Attributes::const_iterator flags = attributes.find(i->first);
        if (flags != attributes.end() && (flags->second & FVM_PROPERTY_DONT_ENUM))
        {
            continue;
        }
        if (timeline && i->second.type == FVM_VALUE_OBJECT &&
            (i->second.object->invocable.callback || i->second.object->constructable.callback ||
             display_binding(self, i->first, i->second.object)))
        {
            continue;
        }
        FVM_Result result = work.step();
        if (result == FVM_OK && !bytes.empty())
        {
            result = append(bytes, "&", 1);
        }
        FVM_Value name;
        if (result == FVM_OK)
        {
            result = fvm_value_string_bytes(&name, i->first.data(), i->first.size());
        }
        if (result == FVM_OK)
        {
            result = field(context, name, bytes, timeline);
        }
        if (result == FVM_OK)
        {
            result = append(bytes, "=", 1);
        }
        if (result == FVM_OK)
        {
            result = field(context, i->second, bytes, timeline);
        }
        if (result != FVM_OK)
        {
            return result;
        }
    }
    return publish(context, bytes, out);
}


/* [GC:] EN: Encode a LoadVars receiver as its script-visible string.
 * RU: Закодировать получатель LoadVars в строку для ActionScript. */
FVM_Result to_string(FVM_Context *context, FVM_Object *self, unsigned int, const FVM_Value *, FVM_Value *out, void *)
{
    return encode_form(context, self, out, false);
}


/* [GC:] EN: Decode the first argument into self, without dispatching a load event.
 * RU: Разобрать поля из первого аргумента в self без события загрузки. */
FVM_Result decode(FVM_Context *context, FVM_Object *self, unsigned int argc, const FVM_Value *argv, FVM_Value *, void *)
{
    if (!argc || !self)
    {
        return FVM_OK;
    }
    FVM_Value text;
    const FVM_Result result = fvm_exec_to_string(context, argv, &text);
    if (result != FVM_OK)
    {
        return result;
    }
    const size_t size = fvm_string_size(text);
    return size <= FVM_DATA_MAX_BYTES ? fvm_data::decode_form(context, self, text.string, size) : FVM_UNSUPPORTED;
}


/* EN: Match a counted method name to a lowercase ASCII selector.
 * RU: Сопоставить название метода заданной длины со строчным ASCII-именем. */
bool method_is(const FVM_Value &method, const char *name)
{
    const size_t size = fvm_string_size(method);
    if (size != std::strlen(name))
    {
        return false;
    }
    for (size_t i = 0; i < size; ++i)
    {
        const char byte = method.string[i];
        if (byte != name[i] && byte != name[i] - 'a' + 'A')
        {
            return false;
        }
    }
    return true;
}


/* [GC:] EN: Append encoded form fields to a URL before any fragment.
 * RU: Добавить кодированные поля формы к URL до его фрагмента. */
FVM_Result query(FVM_Context *context, const FVM_Value &url, const FVM_Value &form, FVM_Value *out)
{
    const size_t size = fvm_string_size(url);
    if (!size || !fvm_string_size(form))
    {
        *out = url;
        return FVM_OK;
    }
    const char *fragment = static_cast<const char *>(std::memchr(url.string, '#', size));
    const size_t end = fragment ? (size_t)(fragment - url.string) : size;
    fvm_detail::vector<char> bytes;
    FVM_Result result = append(bytes, url.string, end);
    if (result == FVM_OK && (!end || (url.string[end - 1] != '?' && url.string[end - 1] != '&')))
    {
        result = append(bytes, std::memchr(url.string, '?', end) ? "&" : "?", 1);
    }
    if (result == FVM_OK)
    {
        result = append(bytes, form.string, fvm_string_size(form));
    }
    if (result == FVM_OK && fragment)
    {
        result = append(bytes, fragment, size - end);
    }
    return result == FVM_OK ? publish(context, bytes, out) : result;
}


/* [GC:] EN: Encode the sender's fields into a POST body or GET query for argv[1].
 * RU: Закодировать поля отправителя как тело POST или запрос GET с ответом в argv[1]. */
FVM_Result send_load(FVM_Context *context, FVM_Object *self, unsigned int argc, const FVM_Value *argv,
    FVM_Value *out, void *)
{
    fvm_value_boolean(out, 0);
    if (!self || argc < 2 || argv[1].type != FVM_VALUE_OBJECT)
    {
        return FVM_OK;
    }
    bool get = false;
    FVM_Result result = FVM_OK;
    if (argc >= 3 && argv[2].type != FVM_VALUE_UNDEFINED)
    {
        FVM_Value method;
        result = fvm_exec_to_string(context, argv + 2, &method);
        get = result == FVM_OK && method_is(method, "get");
        if (result != FVM_OK || (!get && !method_is(method, "post")))
        {
            return result;
        }
    }
    FVM_Value url, form, request_url;
    result = fvm_exec_to_string(context, argv, &url);
    if (result == FVM_OK)
    {
        result = to_string(context, self, 0, 0, &form, 0);
    }
    if (result == FVM_OK && !get)
    {
        return fvm_data::post(context, self, argv[1].object, url, form, out);
    }
    if (result == FVM_OK)
    {
        result = query(context, url, form, &request_url);
    }
    return result == FVM_OK ? fvm_data::request(context, argv[1].object, request_url, out) : result;
}


/* [GC:] EN: Create one LoadVars instance using the captured class's prototype.
 * RU: Создать экземпляр LoadVars из прототипа сохранённого класса. */
FVM_Result construct(FVM_Context *context, FVM_Object *, unsigned int, const FVM_Value *, FVM_Value *out, void *userdata)
{
    FVM_Object *instance = 0;
    FVM_Result result = fvm_object_create(context, &instance);
    if (result == FVM_OK)
    {
        result = fvm_data::initialize(context, instance);
    }
    if (result == FVM_OK)
    {
        instance->prototype = fvm_xml::edge(static_cast<FVM_Object *>(userdata), "prototype");
        *out = fvm_xml::object(instance);
    }
    return result;
}


/* EN: Record one standard LoadVars callback. / RU: Описание обработчика LoadVars. */
struct Binding
{
    unsigned long id;            /* Stable serialized callback ID. */
    const char *name;            /* Public prototype member, null for the constructor. */
    FVM_NativeFunction callback; /* C-native implementation. */
    unsigned int flags;         /* Member-specific Flash version gate. */
};

const Binding bindings[] = { /* LoadVars callbacks, append without renumbering. */
    {4960, 0, construct, 0},
    {4961, "toString", to_string, 0},
    {4962, "decode", decode, 0x0100U},
    {4963, "sendAndLoad", send_load, 0}};
}


/* [GC:] EN/RU: See flashvm/avm1_data.h. / См. flashvm/avm1_data.h. */
extern "C" FVM_Result fvm_avm1_encode_movie_variables(FVM_Context *context, FVM_Object *clip,
    const FVM_Value *url, unsigned int method, FVM_Value *out)
{
    if (!context || !clip || clip->owner != context || clip->resource_kind != FVM_RESOURCE_MOVIECLIP ||
        !url || url->type != FVM_VALUE_STRING || fvm_validate_value(context, url) != FVM_OK || !out ||
        (method != FVM_AVM1_URL_METHOD_GET && method != FVM_AVM1_URL_METHOD_POST))
    {
        return FVM_INVALID_ARGUMENT;
    }
    try
    {
        FVM_NativeCallGuard guard(context);
        FVM_Value form;
        const FVM_Result result = encode_form(context, clip, &form, true);
        if (result != FVM_OK)
        {
            return result;
        }
        if (method == FVM_AVM1_URL_METHOD_GET)
        {
            return query(context, *url, form, out);
        }
        *out = form;
        return FVM_OK;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}


/* [GC:] EN/RU: See data_internal.hpp. / См. data_internal.hpp. */
FVM_Result fvm_loadvars_stage(FVM_Context *context, fvm_detail::map<fvm_detail::string, FVM_Value> &globals)
{
    FVM_Object *klass = 0, *prototype = 0;
    FVM_Result result = fvm_object_create(context, &klass);
    if (result == FVM_OK)
    {
        result = fvm_object_create(context, &prototype);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    klass->prototype = fvm_xml::edge(globals["Function"].object, "prototype");
    prototype->prototype = fvm_xml::edge(globals["Object"].object, "prototype");
    klass->properties["prototype"] = fvm_xml::object(prototype);
    klass->attributes["prototype"] = FVM_PROPERTY_BUILTIN_FLAGS;
    prototype->properties["constructor"] = fvm_xml::object(klass);
    prototype->attributes["constructor"] = FVM_PROPERTY_BUILTIN_FLAGS;
    FVM_NativeEntry entry;
    entry.callback = construct;
    entry.root = klass;
    entry.userdata = klass;
    klass->constructable = klass->invocable = entry;
    globals["LoadVars"] = fvm_xml::object(klass);
    fvm_data::bind(prototype, false);
    for (size_t i = 1; i < sizeof(bindings) / sizeof(bindings[0]); ++i)
    {
        prototype->methods[bindings[i].name].callback = bindings[i].callback;
        prototype->attributes[bindings[i].name] = FVM_PROPERTY_BUILTIN_FLAGS | bindings[i].flags;
    }
    const char form_type[] = "application/x-www-form-urlencoded";
    result = fvm_xml::store_text(context, prototype, "contentType", form_type, sizeof(form_type) - 1);
    prototype->attributes["contentType"] = FVM_PROPERTY_BUILTIN_FLAGS;
    return result;
}


/* EN/RU: See data_internal.hpp. / См. data_internal.hpp. */
unsigned long fvm_loadvars_callback_id(FVM_NativeFunction callback)
{
    for (size_t i = 0; i < sizeof(bindings) / sizeof(bindings[0]); ++i)
    {
        if (bindings[i].callback == callback)
        {
            return bindings[i].id;
        }
    }
    return 0;
}


/* EN/RU: See data_internal.hpp. / См. data_internal.hpp. */
FVM_NativeFunction fvm_loadvars_callback_from_id(unsigned long id)
{
    for (size_t i = 0; i < sizeof(bindings) / sizeof(bindings[0]); ++i)
    {
        if (bindings[i].id == id)
        {
            return bindings[i].callback;
        }
    }
    return 0;
}
