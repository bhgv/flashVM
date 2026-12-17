/* Copyright (c) 2026 bhgv
 * [GC:] EN: Apply a complete RTMP SharedObject transaction before delivering script events.
 * RU: Применять целое сообщение SharedObject RTMP до доставки событий сценария.
 */
#include "remote_shared.hpp"
#include "../connection/net_remoting.hpp"
#include "../movieclip_storage.hpp"
#include "../base_state.hpp"
#include "../../avm2/data_literals.hpp"
#include "../../avm2/library_connections.hpp"
#include "../../avm2/service_events.hpp"
#include "../../core/execution_work_scope.hpp"
#include "../../core/object_root_scope.hpp"
#include "../../core/string_internal.hpp"
#include "../../core/value_vector_root_scope.hpp"
#include "flashvm/property.h"

namespace fvm_remote_shared
{
namespace
{
using namespace fvm_movieclip_storage;
const size_t MaxEvents = 128;    /* Bound staged mutations in one message. */
const size_t MaxArguments = 64;  /* Bound one client method's complete argument list. */


/* [GC:] EN: Stage the next store and event payloads while the native owner barrier holds their values.
 * RU: Подготовить новое хранилище и параметры событий под нативным барьером владельца. */
struct Transaction
{
    Properties named;                         /* Next set of named data fields. */
    Slots numeric;                            /* Next set of indexed data fields. */
    fvm_detail::vector<FVM_Value> notices;    /* SyncEvent changes in wire order. */
    fvm_detail::vector<FVM_Value> messages;   /* Decoded arguments including the handler name. */
    fvm_detail::vector<size_t> ends;           /* Exclusive end of each argument list. */
    FVM_Value status;                         /* Optional NetStatusEvent info. */
    bool ready;                               /* Use success is already seen or staged in this message. */


    /* [GC:] EN: Prepare an independent snapshot of the managed data before decoding.
     * RU: Подготовить независимый снимок данных перед декодированием. */
    explicit Transaction(State &shared) : named(data(shared)->properties), numeric(data(shared)->indexed),
        ready(shared.ready)
    {
        fvm_value_undefined(&status);
    }
};


/* [GC:] EN: Copy counted text to managed storage before retaining it on an event.
 * RU: Скопировать строку заданной длины в управляемое хранилище события. */
FVM_Result text_field(FVM_Object &record, const char *property, const fvm_detail::string &text)
{
    FVM_Value value;
    const FVM_Result result = fvm_native_result(record.owner, fvm_value_string_bytes(&value, text.data(), text.size()), &value);
    if (result == FVM_OK)
    {
        record.properties[property] = value;
    }
    return result;
}


/* [GC:] EN: Stage a synchronization row, with the old value for a sent change or deletion.
 * RU: Подготовить строку синхронизации со старым значением при изменении или удалении. */
FVM_Result notice(FVM_Context *context, Transaction &next, const char *code, const fvm_detail::string *key,
                  const FVM_Value *old)
{
    if (next.notices.size() >= MaxEvents)
    {
        return FVM_UNSUPPORTED;
    }
    FVM_Object *entry = 0;
    FVM_Result result = fvm_object_create(context, &entry);
    if (result != FVM_OK)
    {
        return result;
    }
    entry->resource_kind = FVM_RESOURCE_OBJECT;
    entry->prototype = context->object_builtin_prototype;
    fvm_value_string(&entry->properties["code"], code);
    if (old)
    {
        entry->properties["oldValue"] = *old;
    }
    if (key)
    {
        result = text_field(*entry, "name", *key);
    }
    if (result == FVM_OK)
    {
        next.notices.push_back(object(entry));
    }
    return result;
}


/* [GC:] EN: Apply one decoded field to staging and capture any previous value.
 * RU: Изменить одно поле во временной копии и сохранить прежнее значение. */
template <typename Map, typename Key>
FVM_Result change(FVM_Context *context, Transaction &next, Map &fields, const Key &index,
                  const fvm_detail::string &key, const FVM_Value *value)
{
    FVM_Value old;
    const typename Map::iterator found = fields.find(index);
    fvm_value_undefined(&old);
    if (found != fields.end())
    {
        old = found->second;
    }
    if (value)
    {
        fields[index] = *value;
    }
    else
    {
        fields.erase(index);
    }
    return notice(context, next, value ? "change" : "delete", &key, &old);
}


/* [GC:] EN: Decode the names and values of an update, or the one name of a remove.
 * RU: Декодировать имена и значения обновления либо одно имя удаления. */
FVM_Result fields(FVM_Context *context, Transaction &next, Input input, Event operation)
{
    do
    {
        fvm_detail::string key;
        if (!name(input, key))
        {
            return FVM_INVALID_ARGUMENT;
        }
        if (operation == Success)
        {
            return input.size ? FVM_INVALID_ARGUMENT : notice(context, next, "success", &key, 0);
        }
        FVM_Value value;
        const FVM_Value *replacement = 0;
        if (operation == Change)
        {
            const FVM_Result result = decode(context, input, value);
            if (result != FVM_OK)
            {
                return result;
            }
            replacement = &value;
        }
        unsigned long index;
        const FVM_Result result = fvm_as_index(key.c_str(), &index) ?
            change(context, next, next.numeric, index, key, replacement) :
            change(context, next, next.named, key, key, replacement);
        if (result != FVM_OK)
        {
            return result;
        }
    } while (operation == Change && input.size);
    return input.size ? FVM_INVALID_ARGUMENT : FVM_OK;
}


/* [GC:] EN: Validate one complete event payload, with no callbacks or writes to the live object.
 * RU: Проверить полное тело события без вызовов и записей в действующий объект. */
FVM_Result stage(FVM_Context *context, Transaction &next, Event operation, Input input)
{
    if (operation == UseSuccess || operation == Clear)
    {
        if (input.size)
        {
            return FVM_INVALID_ARGUMENT;
        }
        if (operation == UseSuccess)
        {
            next.ready = true;
            return FVM_OK;
        }
        next.named.clear();
        next.numeric.clear();
        return notice(context, next, "clear", 0, 0);
    }
    if (operation == Change || operation == Remove || operation == Success)
    {
        return fields(context, next, input, operation);
    }
    if (operation == Message)
    {
        fvm_detail::vector<FVM_Value> values;
        FVM_ValueVectorRootScope roots(context, values);
        const FVM_Result result = fvm_sol::read_sequence(context, input.data, input.size, MaxArguments, values);
        if (result != FVM_OK || values.empty() || !valid_callback(values[0]))
        {
            return result == FVM_OK ? FVM_INVALID_ARGUMENT : result;
        }
        for (size_t i = 0; i < values.size(); ++i)
        {
            next.messages.push_back(values[i]);
        }
        next.ends.push_back(next.messages.size());
        return FVM_OK;
    }
    if (operation == Status)
    {
        fvm_detail::string code, level;
        if (!name(input, code) || !name(input, level) || input.size)
        {
            return FVM_INVALID_ARGUMENT;
        }
        FVM_Object *info = 0;
        FVM_Result result = fvm_object_create(context, &info);
        if (result == FVM_OK)
        {
            info->resource_kind = FVM_RESOURCE_OBJECT;
            info->prototype = context->object_builtin_prototype;
            result = text_field(*info, "code", code);
        }
        if (result == FVM_OK)
        {
            result = text_field(*info, "level", level);
            next.status = object(info);
        }
        return result;
    }
    return FVM_UNSUPPORTED;
}


/* [GC:] EN: Deliver the staged events, stopping if a callback releases or replaces the subscription.
 * RU: Доставить события, остановившись при закрытии или замене подписки из обработчика. */
FVM_Result notify(State &shared, Transaction &next, FVM_Value &rows)
{
    const unsigned long generation = shared.generation;
    FVM_Result result = rows.type == FVM_VALUE_OBJECT ?
        fvm_avm2::service_event(*shared.object, fvm_avm2::NativeSyncEvent, "sync", &rows) : FVM_OK;
    if (result == FVM_OK && shared.generation == generation && next.status.type == FVM_VALUE_OBJECT)
    {
        result = fvm_avm2::service_event(*shared.object, fvm_avm2::NativeNetStatusEvent, "netStatus", &next.status);
    }
    size_t start = 0;
    for (size_t i = 0; result == FVM_OK && shared.generation == generation && shared.ready && i < next.ends.size(); ++i)
    {
        if (fvm_avm2::connection_client(*shared.object) != shared.object)
        {
            const FVM_Value &method = next.messages[start];
            result = fvm_avm2::call_connection_client(*shared.object, method.string, fvm_string_size(method),
                next.ends[i] - start - 1U, next.messages.begin() + start + 1U);
        }
        start = next.ends[i];
    }
    return result;
}
}


/* [GC:] EN/RU: See remote_shared.hpp. / См. remote_shared.hpp. */
FVM_Result recv(fvm_net::Connection &connection, bool flex, const void *bytes, size_t size)
{
    Input input = {static_cast<const unsigned char *>(bytes), size};
    fvm_detail::string key;
    unsigned long version, flags, reserved, format;
    if ((flex && (!integer(input, 1, format) || format)) || !name(input, key) ||
        !integer(input, 4, version) || !integer(input, 4, flags) || !integer(input, 4, reserved) || !input.size)
    {
        return FVM_NOT_FOUND;
    }
    State *shared = find(connection, key);
    if (!shared || shared->session != connection.rtmp_session || version < shared->version)
    {
        return FVM_NOT_FOUND;
    }
    FVM_Context *context = shared->object->owner;
    FVM_ObjectRootScope retained(context, shared->object);
    Transaction next(*shared);
    unsigned int events = 0;
    while (input.size)
    {
        unsigned long operation, length;
        if (++events > MaxEvents || !integer(input, 1, operation) || !integer(input, 4, length) ||
            length > input.size)
        {
            return FVM_NOT_FOUND;
        }
        const Input event = {input.data, static_cast<size_t>(length)};
        const FVM_Result result = stage(context, next, static_cast<Event>(operation), event);
        if (result != FVM_OK)
        {
            return result == FVM_OUT_OF_MEMORY ? result : FVM_NOT_FOUND;
        }
        input.data += length;
        input.size -= length;
    }
    FVM_Value rows;
    fvm_value_undefined(&rows);
    if (next.ready && (!next.notices.empty() || !shared->ready))
    {
        FVM_ExecutionWorkScope work(context);
        const FVM_Result result = fvm_avm2::packed_array(context, work, next.notices.size(), next.notices.begin(), rows);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    if (next.ready)
    {
        data(*shared)->properties.swap(next.named);
        data(*shared)->indexed.swap(next.numeric);
        shared->version = version;
        shared->ready = true;
    }
    return notify(*shared, next, rows);
}
}
