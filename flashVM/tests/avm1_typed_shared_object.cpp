/* Copyright (c) 2026 bhgv
 * EN: Round-trip an AMF0 class through local storage and exercise a reentrant initializer.
 * RU: Сохранить класс AMF0 и проверить повторный вход из конструктора при чтении.
 */
#include "avm1_connection_fixture.hpp"
#include "flashvm/avm1_shared_object.h"
#include "flashvm/function.h"
#include "flashvm/exception.h"
#include "../src/details/vector.hpp"

namespace
{
using namespace avm1_connection_test;

struct Store
{
    fvm_detail::vector<unsigned char> bytes; /* Last complete file from the VM. */
    unsigned int read_count;                /* Calls from the current test contexts. */
};

struct Init
{
    FVM_Object *shared;    /* SharedObject class used for a recursive getLocal. */
    unsigned int calls;   /* Constructor invocations. */
    bool fail_once;        /* First invocation raises an ActionScript exception. */
};


/* EN: Wrap a retained object in an argument. / RU: Обернуть удержанный объект в аргумент. */
FVM_Value ref(FVM_Object *object)
{
    FVM_Value result;
    fvm_value_undefined(&result);
    result.type = FVM_VALUE_OBJECT;
    result.object = object;
    return result;
}


/* EN: Read one exposed property using the ordinary object API.
 * RU: Прочитать свойство через открытый API объектов. */
FVM_Value property(FVM_Context *owner, FVM_Object *object, const char *name)
{
    FVM_Value result;
    const FVM_Result read = fvm_object_get(owner, object, name, &result);
    if (read == FVM_NOT_FOUND)
    {
        fvm_value_undefined(&result);
    }
    else
    {
        check(read == FVM_OK, name);
    }
    return result;
}


/* EN: Emulate a complete local storage record. / RU: Эмулировать целую запись локального хранилища. */
FVM_Result storage(const FVM_AVM1SharedObjectRequest *request, void *userdata)
{
    Store &store = *static_cast<Store *>(userdata);
    if (request->operation == FVM_AVM1_SHARED_READ)
    {
        ++store.read_count;
        return store.bytes.empty() ? FVM_NOT_FOUND :
            request->receive(store.bytes.begin(), store.bytes.size(), request->receive_userdata);
    }
    if (request->operation == FVM_AVM1_SHARED_WRITE)
    {
        const unsigned char *data = static_cast<const unsigned char *>(request->bytes);
        store.bytes.assign(data, data + request->size);
    }
    else
    {
        store.bytes.clear();
    }
    return FVM_OK;
}


/* EN: Get the typed test's local scope. / RU: Получить локальную область теста. */
FVM_Value local(FVM_Context *owner, FVM_Object *klass)
{
    const FVM_Value name = text("typed");
    return call(owner, klass, "getLocal", 1, &name);
}


/* EN: Verify fields were installed and that getLocal reuses the loaded record.
 * RU: Проверить готовые поля и повторное получение уже открытой записи. */
FVM_Result initializer(FVM_Context *owner, FVM_Object *instance, unsigned int argc, const FVM_Value *,
                       FVM_Value *out, void *userdata)
{
    Init &init = *static_cast<Init *>(userdata);
    ++init.calls;
    FVM_Object *cached = local(owner, init.shared).object;
    FVM_Object *data = property(owner, cached, "data").object;
    const FVM_Value number = property(owner, instance, "score");
    check(!argc && property(owner, data, "player").object == instance &&
        number.type == FVM_VALUE_NUMBER && number.number == 73, "constructor observes the cached decoded fields");
    if (init.fail_once)
    {
        init.fail_once = false;
        const FVM_Value problem = text("typed constructor stopped");
        return fvm_exception_raise(owner, &problem);
    }
    fvm_value_undefined(out);
    const FVM_Value value = text("ready");
    return fvm_object_set(owner, instance, "initialized", &value);
}


/* EN: Make a test class with a private receiving prototype. / RU: Создать класс с прототипом получателя. */
FVM_Object *make_class(FVM_Context *owner, Init &init, FVM_Object *prototype)
{
    FVM_Object *ctor = 0;
    check(fvm_function_create_native(owner, initializer, &init, prototype, &ctor) == FVM_OK &&
        fvm_gc_pin(owner, ctor) == FVM_OK, "create a retained test constructor");
    const FVM_Value proto = ref(prototype);
    check(fvm_object_set(owner, ctor, "prototype", &proto) == FVM_OK, "install the prototype");
    FVM_Value object;
    check(fvm_get_global(owner, "Object", &object) == FVM_OK, "locate Object");
    const FVM_Value old[] = {text("RetiredStats"), ref(ctor)};
    const FVM_Value now[] = {text("GameStats"), ref(ctor)};
    check(call(owner, object.object, "registerClass", 2, old).boolean &&
        call(owner, object.object, "registerClass", 2, now).boolean, "register two aliases in order");
    return ctor;
}


/* EN: Install context-local storage and borrow its SharedObject class.
 * RU: Установить локальное хранилище и заимствовать его класс SharedObject. */
FVM_Object *configure(FVM_Context *owner, Store &store)
{
    FVM_Value klass;
    check(fvm_get_global(owner, "SharedObject", &klass) == FVM_OK &&
        fvm_avm1_set_shared_object_storage(owner, storage, &store) == FVM_OK, "install the source store");
    return klass.object;
}


/* EN: Write one typed object referenced twice. / RU: Записать типизированный объект с двумя ссылками. */
void save(FVM_Runtime *vm, Store &store)
{
    FVM_Context *owner = context(vm, "file:///typed.swf");
    Init init = {configure(owner, store), 0, false};
    FVM_Object *shared = local(owner, init.shared).object;
    FVM_Object *stats = instance(owner, "Object");
    const FVM_Value ctor = ref(make_class(owner, init, instance(owner, "Object")));
    FVM_Value number;
    fvm_value_number(&number, 73);
    FVM_Object *data = property(owner, shared, "data").object;
    const FVM_Value value = ref(stats);
    check(fvm_object_set(owner, stats, "constructor", &ctor) == FVM_OK &&
        fvm_object_set(owner, stats, "score", &number) == FVM_OK &&
        fvm_object_set(owner, data, "player", &value) == FVM_OK &&
        fvm_object_set(owner, data, "alias", &value) == FVM_OK &&
        call(owner, shared, "flush").boolean, "flush a typed snapshot");
    const unsigned char marker[] = {0x10, 0, 9, 'G', 'a', 'm', 'e', 'S', 't', 'a', 't', 's'};
    bool matched = false;
    for (size_t i = 0; i + sizeof(marker) <= store.bytes.size(); ++i)
    {
        if (!std::memcmp(store.bytes.begin() + i, marker, sizeof(marker)))
        {
            matched = true;
        }
    }
    check(matched && !init.calls, "emit the last alias with the AMF0 typed marker");
    fvm_context_destroy(owner);
}


/* EN: Reload with and without a matching alias, and reject partial records.
 * RU: Перечитать запись с классом и без него, а также отклонить повреждённую запись. */
void load(FVM_Runtime *vm, Store &store, bool registered, bool corrupt)
{
    FVM_Context *owner = context(vm, "file:///typed.swf");
    Init init = {configure(owner, store), 0, false};
    FVM_Object *prototype = instance(owner, "Object");
    const FVM_Value inherited = text("receiving prototype");
    check(fvm_object_set(owner, prototype, "marker", &inherited) == FVM_OK, "mark prototype");
    if (registered)
    {
        make_class(owner, init, prototype);
        FVM_Value replacement;
        fvm_value_undefined(&replacement);
        check(fvm_set_global(owner, "Object", &replacement) == FVM_OK,
            "restoring an alias does not use a public Object lookup");
    }
    const unsigned int reads = store.read_count;
    const FVM_Value loaded = local(owner, init.shared);
    check(store.read_count == reads + 1, "read the complete file once, including reentrant access");
    if (corrupt)
    {
        check(loaded.type == FVM_VALUE_NULL && !init.calls, "reject malformed record before calling constructors");
    }
    else
    {
        check(loaded.type == FVM_VALUE_OBJECT, "reload typed file");
        FVM_Object *data = property(owner, loaded.object, "data").object;
        FVM_Object *stats = property(owner, data, "player").object;
        check(property(owner, data, "alias").object == stats &&
            property(owner, stats, "score").number == 73, "preserve identity and data");
        const FVM_Value marker = property(owner, stats, "marker");
        const FVM_Value initialized = property(owner, stats, "initialized");
        check(registered ? init.calls == 1 && equal(marker, "receiving prototype") && equal(initialized, "ready")
                         : !init.calls && marker.type == FVM_VALUE_UNDEFINED && initialized.type == FVM_VALUE_UNDEFINED,
              "restore the registered prototype or keep an unknown alias as a plain object");
    }
    fvm_context_destroy(owner);
}

/* EN: Retry a failed typed open with the original complete record.
 * RU: Повторить неудачное открытие класса с исходной полной записью. */
void retry_initializer(FVM_Runtime *vm, Store &store)
{
    FVM_Context *owner = context(vm, "file:///typed.swf");
    Init init = {configure(owner, store), 0, true};
    make_class(owner, init, instance(owner, "Object"));
    const FVM_Value name = text("typed");
    FVM_Value result;
    const unsigned int reads = store.read_count;
    check(fvm_object_call(owner, init.shared, "getLocal", 1, &name, &result) == FVM_EXCEPTION &&
        fvm_exception_clear(owner) == FVM_OK && init.calls == 1, "failed initializer propagates the script error");
    check(local(owner, init.shared).type == FVM_VALUE_OBJECT &&
        init.calls == 2 && store.read_count == reads + 2, "retry reloads the record");
    fvm_context_destroy(owner);
}

}


/* EN: Check both supported decode paths and construction after validation.
 * RU: Проверить оба пути чтения и выполнение конструктора после проверки. */
int main()
{
    FVM_Runtime *vm = runtime();
    Store store;
    store.read_count = 0;
    save(vm, store);
    Store unknown = store;
    load(vm, store, true, false);
    Store retry = unknown;
    retry_initializer(vm, retry);
    load(vm, unknown, false, false);
    unknown.bytes[unknown.bytes.size() - 1] = 1;
    load(vm, unknown, true, true);
    fvm_runtime_destroy(vm);
    return EXIT_SUCCESS;
}
