/* Copyright (c) 2026 bhgv
 * EN: Implement local SharedObject lookup, snapshots and owner-thread persistence.
 * RU: Получение локального SharedObject, снимки и сохранение в потоке-владельце.
 */
#include "shared_object.hpp"
#include "../movieclip_state.hpp"
#include "../xml/xml_internal.hpp"
#include "../../core/native_call_guard.hpp"
#include "../base_state.hpp"
#include "flashvm/movieclip.h"
#include "flashvm/gc.h"
#include "flashvm/property.h"
#include "flashvm/standard.h"
#include <cstring>
#include <new>


/* [GC:] EN: Keep the cache entry's explicit instance pin and last committed content.
 * RU: Хранить закреплённый экземпляр записи и последнее сохранённое содержимое. */
struct FVM_LocalSharedObject
{
    FVM_Object *instance;          /* Borrowed object held by an explicit context root. */
    fvm_detail::string name;       /* Original SharedObject name written to the file envelope. */
    fvm_sol::Bytes committed;      /* Canonical bytes used to skip unchanged writes on close. */
    unsigned int version;          /* Source movie version for alias resolution on later writes. */
    FVM_Object *registry;           /* Independently pinned alias registry from the staged SharedObject class. */


    /* [GC:] EN: Borrow the new instance and copy its immutable record name.
     * RU: Заимствовать новый экземпляр и скопировать неизменяемое имя записи. */
    FVM_LocalSharedObject(FVM_Object *created, const fvm_detail::string &filename, unsigned int movie_version,
                          FVM_Object *classes)
        : instance(created), name(filename), version(movie_version), registry(classes)
    {
    }
};

namespace
{
typedef fvm_detail::map<fvm_detail::string, FVM_LocalSharedObject *> Records; /* Context-owned local cache. */
const unsigned int member_version = 0x0080U; /* Local instance methods first visible in SWF6. */
const double max_reserve = 4294967295.0;     /* Portable minimum-space argument bound. */


/* EN: Track one storage read while copying provider-owned bytes.
 * RU: Отслеживать одно чтение хранилища и копировать байты поставщика. */
struct Inbox
{
    fvm_sol::Bytes bytes; /* Private copy of the complete SOL snapshot. */
    bool received;       /* The provider has delivered one result. */


    /* EN: Prepare an empty response buffer. / RU: Подготовить пустой буфер ответа. */
    Inbox() : received(false)
    {
    }
};


/* EN: Accept exactly one complete counted record from a READ callback.
 * RU: Принять одну полную запись заданной длины из READ. */
FVM_Result receive(const void *source, size_t size, void *userdata)
{
    Inbox &inbox = *static_cast<Inbox *>(userdata);
    if (inbox.received || !source || !size || size > FVM_AVM1_SHARED_MAX_BYTES)
    {
        return FVM_INVALID_ARGUMENT;
    }
    try
    {
        const unsigned char *data = static_cast<const unsigned char *>(source);
        inbox.bytes.assign(data, data + size);
        inbox.received = true;
        return FVM_OK;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}


/* EN: Call the borrowed store with the indicated key, bytes, minimum size or read sink.
 * RU: Вызвать заимствованное хранилище с ключом, данными, минимальным размером или приёмником. */
FVM_Result storage(FVM_Context *context, unsigned int operation, const fvm_detail::string &key,
    const fvm_sol::Bytes *bytes, size_t reserve, Inbox *inbox)
{
    FVM_AVM1SharedObjectRequest request = {sizeof(request), operation, key.data(), key.size(),
        bytes ? bytes->begin() : 0, bytes ? bytes->size() : 0, reserve, inbox ? receive : 0, inbox};
    return context->avm1_shared.storage(&request, context->avm1_shared.userdata);
}


/* [GC:] EN: Resolve an exact live cache member rather than trusting a cloned or forged receiver.
 * RU: Найти точный экземпляр сеанса, не доверяя копии или постороннему получателю. */
Records::iterator find(FVM_Context *context, FVM_Object *instance)
{
    Records &records = context->avm1_shared.records;
    for (Records::iterator i = records.begin(); i != records.end(); ++i)
    {
        if (i->second->instance == instance)
        {
            return i;
        }
    }
    return records.end();
}


/* [GC:] EN: Open a fresh data object or restore a complete hosted record.
 * RU: Открыть новый объект данных или восстановить полную запись хоста. */
FVM_Result open(FVM_Context *context, FVM_Object *factories, const fvm_detail::string &key,
                unsigned int version, FVM_Object **out, fvm_sol::Initializers &initializers)
{
    if (context->avm1_shared.storage)
    {
        Inbox inbox;
        const FVM_Result result = storage(context, FVM_AVM1_SHARED_READ, key, 0, 0, &inbox);
        if (result != FVM_NOT_FOUND)
        {
            if (result != FVM_OK || !inbox.received)
            {
                return result == FVM_OK ? FVM_INVALID_ARGUMENT : result;
            }
            return fvm_sol::read(context, factories, fvm_xml::edge(factories, "$solClasses"), version,
                                 inbox.bytes.begin(), inbox.bytes.size(), out, initializers);
        }
    }
    const FVM_Result result = fvm_object_create(context, out);
    if (result == FVM_OK)
    {
        (*out)->prototype = context->object_builtin_prototype;
    }
    return result;
}


/* [GC:] EN: Release both roots owned by a cached record.
 * RU: Снять оба удержания, принадлежащих записи кэша. */
void release(FVM_Context *context, FVM_LocalSharedObject *entry)
{
    if (entry->registry)
    {
        fvm_gc_unpin(context, entry->registry);
    }
    fvm_gc_unpin(context, entry->instance);
    delete entry;
}


/* [GC:] EN: Publish a newly initialized instance after preparing its cache pin and snapshot.
 * RU: Опубликовать новый экземпляр после подготовки закрепления и исходного снимка. */
FVM_Result remember(FVM_Context *context, FVM_Object *instance, FVM_Object *data, FVM_Object *registry,
                     const fvm_detail::string &name, const fvm_detail::string &key, unsigned int version)
{
    fvm_sol::Bytes committed;
    FVM_Result result = context->avm1_shared.storage ? fvm_sol::write(context, data, registry, name, version, committed) : FVM_OK;
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_LocalSharedObject *entry = new FVM_LocalSharedObject(instance, name, version, registry);
    entry->committed.swap(committed);
    result = fvm_gc_pin(context, instance);
    if (result != FVM_OK)
    {
        delete entry;
        return result;
    }
    if (registry && (result = fvm_gc_pin(context, registry)) != FVM_OK)
    {
        fvm_gc_unpin(context, instance);
        delete entry;
        return result;
    }
    try
    {
        context->avm1_shared.records[key] = entry;
    }
    catch (...)
    {
        release(context, entry);
        throw;
    }
    return FVM_OK;
}


/* [GC:] EN: Resolve one allowed local object and return the live instance if already cached.
 * RU: Найти допустимый локальный объект и вернуть уже открытый экземпляр из сеанса. */
FVM_Result get_local(FVM_Context *context, FVM_Object *, unsigned int argc, const FVM_Value *argv, FVM_Value *out,
    void *userdata)
{
    *out = fvm_xml::object(0);
    fvm_detail::string key, name;
    FVM_Result result = fvm_shared_object_key(context, argc, argv, name, key);
    if (result != FVM_OK)
    {
        return result == FVM_NOT_FOUND ? FVM_OK : result;
    }
    const Records::const_iterator prior = context->avm1_shared.records.find(key);
    if (prior != context->avm1_shared.records.end())
    {
        *out = fvm_xml::object(prior->second->instance);
        return FVM_OK;
    }
    unsigned int version = 0;
    result = fvm_movieclip_movie_version(context, context->avm1_target_active ? context->avm1_base_clip : 0, &version);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_NativeCallGuard guard(context);
    FVM_Object *klass = static_cast<FVM_Object *>(userdata), *data = 0, *instance = 0;
    fvm_sol::Initializers initializers;
    result = open(context, klass, key, version, &data, initializers);
    if (result != FVM_OK)
    {
        return result == FVM_OUT_OF_MEMORY ? result : FVM_OK;
    }
    result = fvm_object_create(context, &instance);
    if (result != FVM_OK)
    {
        return result;
    }
    instance->prototype = fvm_xml::edge(klass, "prototype");
    instance->properties["data"] = fvm_xml::object(data);
    instance->attributes["data"] = FVM_PROPERTY_BUILTIN_FLAGS | FVM_PROPERTY_READ_ONLY;
    result = remember(context, instance, data, fvm_xml::edge(klass, "$solClasses"), name, key, version);
    if (result == FVM_OK)
    {
        *out = fvm_xml::object(instance);
    }
    /* [GC:] A constructor can getLocal again or change its own stored fields. The
     * complete object and pre-constructor snapshot are already in the owner cache.
     * RU: Конструктор может повторно вызвать getLocal. Полная запись и исходный
     * снимок уже находятся в кэше владельца. */
    if (result == FVM_OK)
    {
        result = fvm_sol::initialize_classes(context, initializers);
    }
    if (result != FVM_OK && !initializers.empty())
    {
        const Records::iterator failed = context->avm1_shared.records.find(key);
        if (failed != context->avm1_shared.records.end() && failed->second->instance == instance)
        {
            FVM_LocalSharedObject *entry = failed->second;
            context->avm1_shared.records.erase(key);
            release(context, entry);
        }
        *out = fvm_xml::object(0);
    }
    return result;
}


/* [GC:] EN: Persist a complete new snapshot, preserving the previous committed state on failure.
 * RU: Сохранить полный новый снимок с сохранением прежнего состояния при ошибке. */
FVM_Result commit(FVM_Context *context, Records::iterator entry, size_t reserve, bool always)
{
    FVM_LocalSharedObject &record = *entry->second;
    FVM_Object *data = fvm_xml::edge(record.instance, "data");
    fvm_sol::Bytes encoded;
    FVM_Result result = fvm_sol::write(context, data, record.registry, record.name, record.version, encoded);
    if (result != FVM_OK)
    {
        return result;
    }
    if (!always && encoded.size() == record.committed.size() &&
        (encoded.empty() || !std::memcmp(encoded.begin(), record.committed.begin(), encoded.size())))
    {
        return FVM_OK;
    }
    const bool empty = encoded.empty();
    result = storage(context, empty ? FVM_AVM1_SHARED_REMOVE : FVM_AVM1_SHARED_WRITE, entry->first,
        empty ? 0 : &encoded, reserve, 0);
    if (result == FVM_OK || (empty && result == FVM_NOT_FOUND))
    {
        record.committed.swap(encoded);
        return FVM_OK;
    }
    return result;
}


/* [GC:] EN: Save a borrowed receiver and report the host's Boolean acceptance.
 * RU: Записать данные получателя и вернуть логический результат хоста. */
FVM_Result flush(FVM_Context *context, FVM_Object *self, unsigned int argc, const FVM_Value *argv, FVM_Value *out,
    void *)
{
    fvm_value_boolean(out, 0);
    if (!context->avm1_shared.storage || find(context, self) == context->avm1_shared.records.end())
    {
        return FVM_OK;
    }
    double reserve = 0;
    FVM_Result result = argc ? fvm_value_to_number(context, argv, &reserve) : FVM_OK;
    if (result != FVM_OK || reserve > max_reserve)
    {
        return result;
    }
    Records::iterator record = find(context, self);
    if (record == context->avm1_shared.records.end())
    {
        return FVM_OK;
    }
    result = commit(context, record, reserve > 0 ? (size_t)reserve : 0, true);
    fvm_value_boolean(out, result == FVM_OK);
    return result == FVM_OUT_OF_MEMORY ? result : FVM_OK;
}


/* [GC:] EN: Remove the stored record and replace the receiver's data with a fresh Object.
 * RU: Удалить сохранённую запись и заменить её данные новым Object. */
FVM_Result clear(FVM_Context *context, FVM_Object *self, unsigned int, const FVM_Value *, FVM_Value *, void *)
{
    Records::iterator record = find(context, self);
    if (record == context->avm1_shared.records.end())
    {
        return FVM_OK;
    }
    fvm_xml::Properties::iterator field = self->properties.find("data");
    if (field == self->properties.end())
    {
        return FVM_OK;
    }
    FVM_Object *data = 0;
    FVM_Result result = fvm_object_create(context, &data);
    if (result != FVM_OK)
    {
        return result;
    }
    if (context->avm1_shared.storage)
    {
        result = storage(context, FVM_AVM1_SHARED_REMOVE, record->first, 0, 0, 0);
        if (result != FVM_OK && result != FVM_NOT_FOUND)
        {
            return result == FVM_OUT_OF_MEMORY ? result : FVM_OK;
        }
    }
    data->prototype = context->object_builtin_prototype;
    field->second = fvm_xml::object(data);
    record->second->committed.clear();
    return FVM_OK;
}


/* [GC:] EN: Measure the current encoded record, including its envelope.
 * RU: Измерить текущий размер закодированной записи с заголовком. */
FVM_Result get_size(FVM_Context *context, FVM_Object *self, unsigned int, const FVM_Value *, FVM_Value *out, void *)
{
    const Records::iterator record = find(context, self);
    if (record == context->avm1_shared.records.end())
    {
        fvm_value_number(out, 0);
        return FVM_OK;
    }
    fvm_sol::Bytes bytes;
    const FVM_LocalSharedObject &entry = *record->second;
    const FVM_Result result = fvm_sol::write(context, fvm_xml::edge(self, "data"), entry.registry,
                                            entry.name, entry.version, bytes);
    if (result == FVM_OK)
    {
        fvm_value_number(out, (double)bytes.size());
    }
    return result;
}


/* EN: Link one native method to its stable graph callback ID.
 * RU: Связать нативный метод со стабильным ID в графе. */
struct Binding
{
    unsigned long id;            /* Stable callback number. */
    const char *name;            /* Public ActionScript method spelling. */
    FVM_NativeFunction callback; /* Native method implementation. */
};

const Binding methods[] = { /* Local SharedObject callbacks. Keep the existing IDs. */
    {5010, "getLocal", get_local},
    {5011, "flush", flush},
    {5012, "clear", clear},
    {5013, "getSize", get_size}};
}


/* [GC:] EN/RU: See shared_object.hpp. / См. shared_object.hpp. */
FVM_Result fvm_shared_object_stage(FVM_Context *context, fvm_xml::Properties &globals)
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
    const char *const factories[] = {"Date", "XML"};
    const char *const slots[] = {"$solDate", "$solXML"};
    for (size_t i = 0; i < sizeof(factories) / sizeof(factories[0]); ++i)
    {
        klass->properties[slots[i]] = globals[factories[i]];
        klass->attributes[slots[i]] = FVM_PROPERTY_BUILTIN_FLAGS | FVM_PROPERTY_READ_ONLY;
    }
    klass->properties["$solClasses"] = fvm_xml::object(fvm_base_object_class_registry(context, globals["Object"].object));
    klass->attributes["$solClasses"] = FVM_PROPERTY_BUILTIN_FLAGS | FVM_PROPERTY_READ_ONLY;
    FVM_NativeEntry entry;
    entry.callback = get_local;
    entry.root = klass;
    entry.userdata = klass;
    klass->methods["getLocal"] = entry;
    klass->attributes["getLocal"] = FVM_PROPERTY_BUILTIN_FLAGS;
    for (size_t i = 1; i < sizeof(methods) / sizeof(methods[0]); ++i)
    {
        prototype->methods[methods[i].name].callback = methods[i].callback;
        prototype->attributes[methods[i].name] = FVM_PROPERTY_BUILTIN_FLAGS | member_version;
    }
    globals["SharedObject"] = fvm_xml::object(klass);
    return FVM_OK;
}


/* EN/RU: See flashvm/avm1_shared_object.h. / См. flashvm/avm1_shared_object.h. */
extern "C" FVM_Result fvm_avm1_set_shared_object_storage(FVM_Context *context, FVM_AVM1SharedObjectStorage callback,
    void *userdata)
{
    if (!context || context->destroying || context->gc_collecting || context->gc_releasing ||
        !context->avm1_shared.records.empty() || (!callback && userdata))
    {
        return FVM_INVALID_ARGUMENT;
    }
    context->avm1_shared.storage = callback;
    context->avm1_shared.userdata = userdata;
    return FVM_OK;
}


/* [GC:] EN/RU: See shared_object.hpp. / См. shared_object.hpp. */
void fvm_shared_objects_close(FVM_Context *context)
{
    Records &records = context->avm1_shared.records;
    if (records.empty())
    {
        return;
    }
    FVM_NativeCallGuard guard(context);
    for (Records::iterator i = records.begin(); i != records.end(); ++i)
    {
        if (context->avm1_shared.storage)
        {
            try
            {
                commit(context, i, 0, false);
            }
            catch (...)
            {
                /* Destruction still releases every record if a host or allocator fails. */
            }
        }
        release(context, i->second);
    }
    records.clear();
}


/* EN/RU: See shared_object.hpp. / См. shared_object.hpp. */
unsigned long fvm_shared_object_callback_id(FVM_NativeFunction callback)
{
    for (size_t i = 0; i < sizeof(methods) / sizeof(methods[0]); ++i)
    {
        if (methods[i].callback == callback)
        {
            return methods[i].id;
        }
    }
    return 0;
}


/* EN/RU: See shared_object.hpp. / См. shared_object.hpp. */
FVM_NativeFunction fvm_shared_object_callback_from_id(unsigned long id)
{
    for (size_t i = 0; i < sizeof(methods) / sizeof(methods[0]); ++i)
    {
        if (methods[i].id == id)
        {
            return methods[i].callback;
        }
    }
    return 0;
}
