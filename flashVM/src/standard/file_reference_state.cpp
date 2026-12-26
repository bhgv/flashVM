/* Copyright (c) 2026 bhgv
 * EN: Common chooser requests and FileReference metadata transactions.
 * RU: Общие запросы выбора и транзакции метаданных FileReference.
 */
#include "file_reference_state.hpp"
#include "../avm2/library_files.hpp"
#include "../avm2/library_services.hpp"
#include "../core/optional_method.hpp"
#include "flashvm/broadcaster.h"
#include <climits>
#include <cstring>
#include <new>

namespace fvm_file
{
using namespace fvm_movieclip_storage;
const char LoadedDataKey[] = "$as3Data"; /* [GC:] Hidden loaded data edge. / Скрытая ссылка на загруженные данные. */
namespace
{


/* EN: Fence a host request against synchronous delivery and replacement.
 * RU: Защитить запрос хосту от синхронной доставки и замены обработчика. */
class HostRequest
{
    FVM_AVM1FileBinding &host_; /* Borrows the binding during one request. */
    HostRequest(const HostRequest &);
    HostRequest &operator=(const HostRequest &);

  public:


    /* EN: Mark host busy. / RU: Пометить хост как занятый. */
    explicit HostRequest(FVM_AVM1FileBinding &host) : host_(host)
    {
        host_.dispatching = true;
    }


    /* EN: Release the dispatch flag. / RU: Снять флаг вызова. */
    ~HostRequest()
    {
        host_.dispatching = false;
    }
};


/* EN: Scope the borrowed SAVE bytes to one host request, including exceptions.
 * RU: Ограничить заимствование байтов SAVE одним запросом, включая исключения. */
class SaveBorrow
{
    State &file_; /* EN/RU: Borrowed receiver state. / Состояние получателя. */
    SaveBorrow(const SaveBorrow &);
    SaveBorrow &operator=(const SaveBorrow &);

  public:


    /* EN: Publish serial and counted snapshot until this scope ends.
     * RU: Опубликовать serial и снимок до конца области. */
    SaveBorrow(State &file, unsigned long serial, const unsigned char *data, size_t count) : file_(file)
    {
        file_.save_request = serial;
        file_.save_data = data;
        file_.save_count = count;
    }


    /* EN: Clear all borrowed fields, preserving only accepted transfer size elsewhere.
     * RU: Очистить заимствованные поля, сохранив отдельно принятый размер передачи. */
    ~SaveBorrow()
    {
        file_.save_request = 0;
        file_.save_data = 0;
        file_.save_count = 0;
    }
};


/* EN: Release state without calling the host from the collector.
 * RU: Освободить состояние без вызова контейнера из сборщика мусора. */
void release(void *data)
{
    delete static_cast<State *>(data);
}


/* [GC:] EN: Retain optional host text as a VM value. Missing text yields undefined.
 * RU: Сохранить строку хоста в VM. Отсутствующая строка даёт undefined. */
FVM_Result stored_text(FVM_Context *context, const char *text, FVM_Value &out)
{
    if (!text)
    {
        fvm_value_undefined(&out);
        return FVM_OK;
    }
    const FVM_Result result = fvm_value_string(&out, text);
    return fvm_native_result(context, result, &out);
}


/* [GC:] EN: Construct a Date with the supplied milliseconds if the host supplied one.
 * RU: Создать Date со временем в миллисекундах, если хост передал его. */
FVM_Result stored_date(FVM_Context *context, FVM_Object *klass, bool present, double milliseconds, FVM_Value &out)
{
    if (!present)
    {
        fvm_value_undefined(&out);
        return FVM_OK;
    }
    FVM_Object *instance = 0;
    const FVM_Value argument = number(milliseconds);
    const FVM_Result result = fvm_function_construct(context, klass, 1, &argument, &instance);
    out = object(instance);
    return result;
}
}


/* EN/RU: See file_reference_state.hpp. / См. file_reference_state.hpp. */
State *state(FVM_Context *context, FVM_Object *self, int kind)
{
    return self && self->owner == context && self->resource_kind == kind ?
        static_cast<State *>(self->resource) : 0;
}


/* EN/RU: See file_reference_state.hpp. / См. file_reference_state.hpp. */
FVM_Result metadata(FVM_Context *context, FVM_Object *self, const char *key, FVM_Value &out)
{
    fvm_value_undefined(&out);
    if (!state(context, self))
    {
        return FVM_NOT_FOUND;
    }
    return field(self->resource_result.object, key, out);
}


/* [GC:] EN/RU: See file_reference_state.hpp. / См. file_reference_state.hpp. */
FVM_Result construct(FVM_Context *context, FVM_Object *klass, int kind, FVM_Object **out)
{
    FVM_Object *instance = 0, *prototype = 0;
    FVM_Result result = private_object(klass, "prototype", prototype);
    if (result == FVM_OK)
    {
        result = fvm_object_create(context, &instance);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    instance->prototype = prototype;
    result = fvm_broadcaster_initialize(context, instance);
    if (result != FVM_OK)
    {
        return result;
    }
    State *file = new (std::nothrow) State;
    if (!file)
    {
        return FVM_OUT_OF_MEMORY;
    }
    instance->resource_kind = kind;
    instance->resource = file;
    instance->release_resource = release;
    FVM_Object *private_slots = 0;
    result = fvm_object_create(context, &private_slots);
    if (result == FVM_OK)
    {
        instance->resource_result = object(private_slots);
        instance->resource_result_valid = true;
        *out = instance;
    }
    return result;
}


/* [GC:] EN/RU: See file_reference_state.hpp. / См. file_reference_state.hpp. */
FVM_Result host_request(FVM_Context *context, FVM_Object *self, const FVM_AVM1FileRequest &info)
{
    FVM_AVM1FileBinding &host = context->avm1_file;
    HostRequest dispatch(host);
    return host.callback(context, self, &info, host.userdata);
}


/* [GC:] EN/RU: See file_reference_state.hpp. / См. file_reference_state.hpp. */
FVM_Result queue(FVM_Context *context, FVM_Object *self, State &file, FVM_AVM1FileRequest &info, FVM_Value *out,
    const unsigned char *save_data, size_t save_count)
{
    FVM_AVM1FileBinding &host = context->avm1_file;
    if (host.serial == ULONG_MAX)
    {
        return FVM_UNSUPPORTED;
    }
    info.serial = ++host.serial;
    FVM_Result result;
    if (info.operation == FVM_AVM1_FILE_SAVE)
    {
        SaveBorrow borrowed(file, info.serial, save_data, save_count);
        result = host_request(context, self, info);
    }
    else
    {
        result = host_request(context, self, info);
    }
    if (result == FVM_OK)
    {
        if (file.generation != host.generation)
        {
            file.selection = 0;
        }
        file.serial = info.serial;
        file.generation = host.generation;
        file.operation = info.operation;
        file.selected = false;
        file.opened = false;
        file.received = 0;
        file.save_total = info.operation == FVM_AVM1_FILE_SAVE ? save_count : 0;
        if (self->resource_kind == FVM_RESOURCE_FILE_REFERENCE &&
            (info.operation == FVM_AVM1_FILE_LOAD || info.operation == FVM_AVM1_FILE_BROWSE ||
             info.operation == FVM_AVM1_FILE_DOWNLOAD || info.operation == FVM_AVM1_FILE_SAVE))
        {
            /* [GC:] EN: Drop old data only on an accepted operation.
             * RU: Снять старые данные только после принятия операции. */
            self->resource_result.object->properties.find(LoadedDataKey)->second = object(0);
        }
        fvm_value_boolean(out, 1);
    }
    return result == FVM_NOT_FOUND || result == FVM_UNSUPPORTED ? FVM_OK : result;
}


/* [GC:] EN/RU: See file_reference_state.hpp. / См. file_reference_state.hpp. */
FVM_Result notify(FVM_Context *context, FVM_Object *self, const char *event, unsigned int count, double a, double b)
{
    const fvm_avm2::GlobalNative id = fvm_avm2::service_value_id(context, self);
    if (id == fvm_avm2::NativeFileReference || id == fvm_avm2::NativeFileReferenceList)
    {
        return fvm_avm2::file_event(*self, event, a, b);
    }
    FVM_Value values[4];
    FVM_Result result = fvm_value_string(&values[0], event);
    if (result == FVM_OK)
    {
        values[1] = object(self);
        values[2] = number(a);
        values[3] = number(b);
        result = fvm_object_call_optional_args(context, self, "broadcastMessage", count + 2, values);
    }
    return result;
}


/* EN/RU: See file_reference_state.hpp. / См. file_reference_state.hpp. */
bool basename(const char *text)
{
    return text && *text && std::strcmp(text, ".") && std::strcmp(text, "..") &&
        !std::strchr(text, '/') && !std::strchr(text, '\\') && !std::strchr(text, ':');
}


/* [GC:] EN/RU: See file_reference_state.hpp. / См. file_reference_state.hpp. */
FVM_Result apply_selection(FVM_Context *context, FVM_Object *self, State &file, const FVM_AVM1FileSelection &entry)
{
    if (file.selected || file.operation == FVM_AVM1_FILE_UPLOAD || file.operation == FVM_AVM1_FILE_LOAD ||
        !entry.selection || !basename(entry.name) ||
        (file.operation == FVM_AVM1_FILE_SAVE && entry.size != file.save_total) ||
        (entry.flags & ~(FVM_AVM1_FILE_HAS_CREATION_DATE | FVM_AVM1_FILE_HAS_MODIFICATION_DATE)))
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Value name, type, creator, creation, modification;
    FVM_Result result = stored_text(context, entry.name, name);
    if (result == FVM_OK)
    {
        result = stored_text(context, entry.type, type);
    }
    if (result == FVM_OK)
    {
        result = stored_text(context, entry.creator, creator);
    }
    Properties &metadata = self->resource_result.object->properties;
    FVM_Object *date_class = metadata.find("$date")->second.object;
    if (result == FVM_OK)
    {
        result = stored_date(context, date_class, (entry.flags & FVM_AVM1_FILE_HAS_CREATION_DATE) != 0,
            entry.creation_ms, creation);
    }
    if (result == FVM_OK)
    {
        result = stored_date(context, date_class, (entry.flags & FVM_AVM1_FILE_HAS_MODIFICATION_DATE) != 0,
            entry.modification_ms, modification);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    metadata.find("name")->second = name;
    metadata.find("type")->second = type;
    metadata.find("size")->second = number(static_cast<double>(entry.size));
    metadata.find("creator")->second = creator;
    metadata.find("creationDate")->second = creation;
    metadata.find("modificationDate")->second = modification;
    file.selection = (file.operation == FVM_AVM1_FILE_DOWNLOAD || file.operation == FVM_AVM1_FILE_SAVE) ?
        0 : entry.selection;
    file.selected = true;
    if (file.operation == FVM_AVM1_FILE_BROWSE)
    {
        file.serial = 0;
    }
    return FVM_OK;
}

}
