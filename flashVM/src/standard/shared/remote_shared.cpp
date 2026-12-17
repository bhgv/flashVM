/* Copyright (c) 2026 bhgv
 * [GC:] EN: Bind remote shared objects to the same admitted persistent RTMP session as NetConnection.
 * RU: Привязывать удалённые SharedObject к разрешённой постоянной сессии RTMP NetConnection.
 */
#include "remote_shared.hpp"
#include "../connection/rtmp_session.hpp"
#include "../connection/rtmp_uri.h"
#include "../movieclip_storage.hpp"
#include "../base_state.hpp"
#include "../../core/string_internal.hpp"
#include "flashvm/property.h"
#include "flashvm/utf8.h"
#include <cstring>

namespace fvm_remote_shared
{
namespace
{
using namespace fvm_movieclip_storage;
const char Subscriptions[] = "$sharedSubscriptions"; /* [GC:] Table owned by the application session. */
const unsigned long Application = 7; /* [GC:] Private indexed connection link on each shared object. */
const size_t MaxSubscriptions = 32;   /* Maximum explicitly subscribed objects per application. */
const size_t MaxDirty = 128;          /* Maximum pending named changes per object. */
const size_t MaxName = 1024;          /* Counted bytes allowed in a shared object or property name. */
const double DefaultPeriod = 100.0;   /* Ten automatic update opportunities per second. */


/* EN: Release the native record without touching other VM objects during collection.
 * RU: Освободить нативную запись, не обращаясь к другим объектам при сборке мусора. */
void release(void *raw)
{
    delete static_cast<State *>(raw);
}


/* EN: Validate a counted nonempty key before using it as a wire name.
 * RU: Проверить непустой ключ перед использованием в сообщении. */
bool key_text(const FVM_Value &key)
{
    const size_t size = fvm_string_size(key);
    return key.type == FVM_VALUE_STRING && size && size <= MaxName && !std::memchr(key.string, 0, size) &&
        fvm_utf8_validate(key.string, size, 0) == FVM_UTF8_OK;
}


/* [GC:] EN: Borrow the managed table of subscriptions on this connection.
 * RU: Заимствовать управляемую таблицу подписок соединения. */
FVM_Object *table(fvm_net::Connection &connection)
{
    FVM_Object *out = 0;
    private_object(connection.storage, Subscriptions, out);
    return out;
}


/* [GC:] EN: Borrow the traced, still-current application for this subscription.
 * RU: Заимствовать удерживаемое действующее приложение подписки. */
fvm_net::Connection *bound(State &shared)
{
    const Slots::const_iterator edge = shared.object->indexed.find(Application);
    FVM_Object *object = edge != shared.object->indexed.end() && edge->second.type == FVM_VALUE_OBJECT
        ? edge->second.object : 0;
    fvm_net::Connection *app = fvm_net::connection(shared.object->owner, object);
    return app && shared.session && app->rtmp_session == shared.session ? app : 0;
}


/* [GC:] EN: Submit one wire message without entering script or waiting for the peer.
 * RU: Поставить сообщение в очередь без входа в сценарий и ожидания узла. */
FVM_Result submit(State &shared, unsigned long session, const fvm_sol::Bytes &message)
{
    return fvm_net::rtmp_request(shared.object->owner, FVM_AVM1_RTMP_SEND_SHARED, session, 0,
                                message.begin(), message.size());
}


/* [GC:] EN: Send an empty Use or Release event on the specified session.
 * RU: Отправить событие Use или Release без тела в указанной сессии. */
FVM_Result subscription(State &shared, unsigned long session, Event code)
{
    fvm_sol::Bytes message, empty;
    header(message, shared.name, code == Use ? 0 : shared.version, shared.persistent);
    const FVM_Result result = append(message, code, 0, empty);
    return result == FVM_OK ? submit(shared, session, message) : result;
}


/* [GC:] EN: Retire one subscription without running script or sending any bytes.
 * RU: Завершить одну подписку без выполнения сценария или отправки байтов. */
void detach(State &shared)
{
    ++shared.generation;
    shared.session = shared.version = 0;
    shared.ready = false;
    shared.due = 0;
    shared.dirty.clear();
    shared.object->indexed.erase(Application);
}


}


/* EN: Validate a single-level callback and exclude inherited VM lifecycle methods.
 * RU: Проверить одноуровневый callback и исключить методы жизненного цикла ВМ. */
bool valid_callback(const FVM_Value &key)
{
    if (!key_text(key) || !fvm_rtmp_segment(key.string, fvm_string_size(key)))
    {
        return false;
    }
    return std::strcmp(key.string, "constructor") && std::strcmp(key.string, "prototype") &&
        !std::memchr(key.string, '.', fvm_string_size(key));
}


/* [GC:] EN/RU: See remote_shared.hpp. / См. remote_shared.hpp. */
State *state(FVM_Object &object)
{
    return object.release_resource == release ? static_cast<State *>(object.resource) : 0;
}


/* [GC:] EN/RU: See remote_shared.hpp. / См. remote_shared.hpp. */
FVM_Object *data(State &shared)
{
    FVM_Object *object = 0;
    private_object(shared.object, "data", object);
    return object;
}


/* [GC:] EN/RU: See remote_shared.hpp. / См. remote_shared.hpp. */
State *find(fvm_net::Connection &connection, const fvm_detail::string &name)
{
    FVM_Object *list = table(connection);
    FVM_Object *instance = 0;
    return list && private_object(list, name.c_str(), instance) == FVM_OK ? state(*instance) : 0;
}


/* [GC:] EN/RU: See remote_shared.hpp. / См. remote_shared.hpp. */
FVM_Result create(FVM_Object &klass, const FVM_Value *args, unsigned int encoding, FVM_Value &out)
{
    FVM_Context *context = klass.owner;
    FVM_RTMPAddress parsed;
    const bool path = args[1].type != FVM_VALUE_NULL;
    if (!key_text(args[0]) || !fvm_rtmp_segment(args[0].string, fvm_string_size(args[0])) ||
        (path && !fvm_rtmp_address(args[1].string, fvm_string_size(args[1]), &parsed)) ||
        args[2].type == FVM_VALUE_STRING)
    {
        return FVM_UNSUPPORTED;
    }
    FVM_Object *instance = 0, *fields = 0;
    FVM_Result result = fvm_object_create(context, &instance);
    if (result == FVM_OK)
    {
        result = fvm_object_create(context, &fields);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    fields->prototype = context->object_builtin_prototype;
    fields->resource_kind = FVM_RESOURCE_OBJECT;
    private_object(&klass, "prototype", instance->prototype);
    instance->properties["data"] = object(fields);
    instance->attributes["data"] = FVM_PROPERTY_BUILTIN_FLAGS | FVM_PROPERTY_READ_ONLY;
    State *shared = new State();
    instance->resource = shared;
    instance->release_resource = release;
    shared->object = instance;
    shared->name = fvm_detail::string(args[0].string, fvm_string_size(args[0]));
    if (path)
    {
        shared->path = fvm_detail::string(args[1].string, fvm_string_size(args[1]));
    }
    shared->persistent = args[2].boolean != 0;
    shared->secure = args[3].boolean != 0;
    shared->encoding = encoding;
    shared->period = DefaultPeriod;
    out = object(instance);
    return FVM_OK;
}


/* [GC:] EN/RU: See remote_shared.hpp. / См. remote_shared.hpp. */
FVM_Result connect(State &shared, FVM_Object *connection)
{
    FVM_Context *context = shared.object->owner;
    fvm_net::Connection *application = fvm_net::connection(context, connection);
    if (!application || !application->rtmp_session || bound(shared))
    {
        return FVM_NOT_FOUND;
    }
    const Properties::const_iterator uri = application->storage->properties.find("uri");
    if (uri == application->storage->properties.end())
    {
        return FVM_NOT_FOUND;
    }
    const FVM_Value &endpoint = uri->second;
    if (!fvm_net::rtmp_allowed(context, endpoint) ||
        (!shared.path.empty() && shared.path != fvm_detail::string(endpoint.string, fvm_string_size(endpoint))) ||
        (shared.secure && std::strncmp(endpoint.string, "rtmps://", 8)))
    {
        return FVM_NOT_FOUND;
    }
    FVM_Object *list = table(*application);
    if (!list)
    {
        const FVM_Result result = fvm_object_create(context, &list);
        if (result != FVM_OK)
        {
            return result;
        }
        application->storage->properties[Subscriptions] = object(list);
    }
    if (list->properties.size() >= MaxSubscriptions || list->properties.find(shared.name) != list->properties.end())
    {
        return FVM_NOT_FOUND;
    }
    FVM_Result result;
    try
    {
        shared.object->indexed[Application] = object(connection);
        list->properties[shared.name] = object(shared.object);
        result = subscription(shared, application->rtmp_session, Use);
    }
    catch (...)
    {
        list->properties.erase(shared.name);
        shared.object->indexed.erase(Application);
        throw;
    }
    if (result == FVM_OK)
    {
        ++shared.generation;
        shared.session = application->rtmp_session;
    }
    else
    {
        list->properties.erase(shared.name);
        shared.object->indexed.erase(Application);
    }
    return result;
}


/* [GC:] EN/RU: See remote_shared.hpp. / См. remote_shared.hpp. */
FVM_Result close(State &shared)
{
    fvm_net::Connection *application = bound(shared);
    if (application)
    {
        const FVM_Result result = subscription(shared, shared.session, Release);
        if (result != FVM_OK)
        {
            return result;
        }
        FVM_Object *list = table(*application);
        if (list)
        {
            list->properties.erase(shared.name);
        }
    }
    detach(shared);
    return FVM_OK;
}


/* [GC:] EN/RU: See remote_shared.hpp. / См. remote_shared.hpp. */
void retire(fvm_net::Connection &connection)
{
    FVM_Object *list = table(connection);
    if (list)
    {
        for (Properties::const_iterator i = list->properties.begin(); i != list->properties.end(); ++i)
        {
            if (State *shared = state(*i->second.object))
            {
                detach(*shared);
            }
        }
        connection.storage->properties.erase(Subscriptions);
    }
}


/* [GC:] EN/RU: See remote_shared.hpp. / См. remote_shared.hpp. */
FVM_Result broadcast(State &shared, const FVM_Value &method, const FVM_Value *args, size_t count)
{
    if (!bound(shared) || !valid_callback(method))
    {
        return FVM_INVALID_ARGUMENT;
    }
    fvm_sol::Bytes packet, values;
    header(packet, shared.name, shared.version, shared.persistent);
    FVM_Result result = encode(shared.object->owner, FVM_AMF_ENCODING_0, 1, &method, values);
    if (result == FVM_OK && count)
    {
        result = encode(shared.object->owner, shared.encoding, count, args, values);
    }
    if (result == FVM_OK)
    {
        result = append(packet, Message, 0, values);
    }
    return result == FVM_OK ? submit(shared, shared.session, packet) : result;
}


/* [GC:] EN/RU: See remote_shared.hpp. / См. remote_shared.hpp. */
FVM_Result mark(State &shared, const FVM_Value &property)
{
    if (!key_text(property))
    {
        return FVM_INVALID_ARGUMENT;
    }
    const fvm_detail::string key(property.string, fvm_string_size(property));
    if (shared.dirty.size() >= MaxDirty && shared.dirty.find(key) == shared.dirty.end())
    {
        return FVM_UNSUPPORTED;
    }
    shared.dirty[key] = true;
    return FVM_OK;
}


/* [GC:] EN/RU: See remote_shared.hpp. / См. remote_shared.hpp. */
FVM_Result flush(State &shared)
{
    if (!shared.ready || !bound(shared) || shared.dirty.empty())
    {
        return FVM_OK;
    }
    fvm_sol::Bytes message;
    header(message, shared.name, shared.version, shared.persistent);
    FVM_Object *fields = data(shared);
    fvm_detail::map<fvm_detail::string, bool>::iterator i = shared.dirty.begin();
    for (; i != shared.dirty.end(); ++i)
    {
        const fvm_detail::string &key = i->first;
        unsigned long index;
        const FVM_Value *value = 0;
        if (fvm_as_index(key.c_str(), &index))
        {
            const Slots::const_iterator entry = fields->indexed.find(index);
            value = entry == fields->indexed.end() ? 0 : &entry->second;
        }
        else
        {
            const Properties::const_iterator entry = fields->properties.find(key);
            value = entry == fields->properties.end() ? 0 : &entry->second;
        }
        fvm_sol::Bytes values;
        FVM_Result result = value ? encode(shared.object->owner, shared.encoding, 1, value, values) : FVM_OK;
        if (result == FVM_OK)
        {
            result = append(message, value ? RequestChange : RequestRemove, &key, values);
        }
        if (result == FVM_UNSUPPORTED && i != shared.dirty.begin())
        {
            break;
        }
        if (result != FVM_OK)
        {
            return result;
        }
    }
    const FVM_Result result = submit(shared, shared.session, message);
    if (result == FVM_OK)
    {
        while (shared.dirty.begin() != i)
        {
            shared.dirty.erase(shared.dirty.begin()->first);
        }
        shared.due = fvm_net::clock() + shared.period;
    }
    return result;
}


/* [GC:] EN/RU: See remote_shared.hpp. / См. remote_shared.hpp. */
FVM_Result poll(FVM_Context *context, int &pending)
{
    const double now = fvm_net::clock();
    for (fvm_net::Connection *app = context->avm1_data.connections; app; app = app->next)
    {
        FVM_Object *list = table(*app);
        if (!app->rtmp_open || !list)
        {
            continue;
        }
        for (Properties::const_iterator i = list->properties.begin(); i != list->properties.end(); ++i)
        {
            State *shared = state(*i->second.object);
            if (shared && shared->ready && !shared->manual && !shared->dirty.empty())
            {
                pending = 1;
                if (now >= shared->due)
                {
                    const FVM_Result result = flush(*shared);
                    if (result == FVM_UNSUPPORTED)
                    {
                        shared->due = now + shared->period;
                    }
                    else if (result != FVM_OK)
                    {
                        return result;
                    }
                }
            }
        }
    }
    return FVM_OK;
}
}
