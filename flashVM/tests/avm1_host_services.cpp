/* Copyright (c) 2026 bhgv
 * EN: Exercise SWF8 container methods through the explicit owner-thread host APIs.
 * RU: Проверить методы контейнера SWF8 через явные API потока-владельца.
 */
#include "flashvm/avm1_external.h"
#include "flashvm/avm1_file_reference.h"
#include "flashvm/function.h"
#include "flashvm/gc.h"
#include "flashvm/serialization.h"
#include "flashvm/standard.h"
#include "flashvm/table.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace
{
const unsigned char swf7[] = {'F', 'W', 'S', 7, 18, 0, 0, 0, 8, 0, 0, 12, 1, 0, 0x40, 0, 0, 0}; /* Empty SWF 7 root. */

/* EN: Stop the probe with a precise failure message. / RU: Остановить тест с точной ошибкой. */
void check(bool valid, const char *description)
{
    if (!valid)
    {
        std::fprintf(stderr, "%s\n", description);
        std::exit(1);
    }
}


/* EN: Borrow one object-valued member. / RU: Получить объект из свойства. */
FVM_Object *property(FVM_Context *context, FVM_Object *object, const char *key)
{
    FVM_Value result;
    check(fvm_object_get(context, object, key, &result) == FVM_OK && result.type == FVM_VALUE_OBJECT, key);
    return result.object;
}


/* EN: Return a validated test text view. / RU: Вернуть строку для теста. */
FVM_Value text(const char *chars)
{
    FVM_Value result;
    check(fvm_value_string(&result, chars) == FVM_OK, "create string");
    return result;
}


/* EN: Return a borrowed same-context object argument. / RU: Вернуть объект текущего контекста. */
FVM_Value object(FVM_Object *instance)
{
    FVM_Value result;
    fvm_value_undefined(&result);
    result.type = FVM_VALUE_OBJECT;
    result.object = instance;
    return result;
}


/* EN: Execute one script-visible native method. / RU: Выполнить один метод ActionScript. */
FVM_Value call(FVM_Context *context, FVM_Object *self, const char *name,
    unsigned int count = 0, const FVM_Value *args = 0)
{
    FVM_Value result;
    check(fvm_object_call(context, self, name, count, args, &result) == FVM_OK, name);
    return result;
}


/* EN: Store the host's observable traffic. / RU: Хранить наблюдаемые вызовы хоста. */
struct Trace
{
    FVM_Object *receiver;  /* Exact receiver expected by the registered callback. */
    unsigned long serial;  /* Last file request serial. */
    unsigned int selects;  /* Delivered select notifications. */
    unsigned int completed; /* Delivered completion notifications. */
    unsigned int cancelled; /* Requests explicitly cancelled by ActionScript. */
    unsigned long expected_selection; /* Token expected in the next upload. */


    /* EN: Start before host traffic. / RU: Начать до первых запросов. */
    Trace() : receiver(0), serial(0), selects(0), completed(0), cancelled(0), expected_selection(41)
    {
    }
};


/* EN: Expose one method and authorize one callback name. / RU: Разрешить один метод и один обработчик. */
FVM_Result external_host(FVM_Context *, unsigned int operation, const char *, const char *name,
    unsigned int count, const FVM_Value *args, FVM_Value *out, void *)
{
    if (operation == FVM_AVM1_EXTERNAL_REGISTER)
    {
        return std::strcmp(name, "callback") ? FVM_NOT_FOUND : FVM_OK;
    }
    if (std::strcmp(name, "echo"))
    {
        return FVM_NOT_FOUND;
    }
    check(operation == FVM_AVM1_EXTERNAL_CALL && count == 1, "forward the container call arguments");
    *out = args[0];
    return FVM_OK;
}


/* EN: Verify captured this and return the input. / RU: Проверить сохранённый this и вернуть аргумент. */
FVM_Result script_callback(FVM_Context *, FVM_Object *self, unsigned int argc, const FVM_Value *args,
    FVM_Value *out, void *userdata)
{
    Trace &trace = *static_cast<Trace *>(userdata);
    check(self == trace.receiver && argc == 1, "preserve callback this and arguments");
    *out = args[0];
    return FVM_OK;
}


/* EN: Accept a local test chooser or transfer. / RU: Принять тестовый выбор или передачу. */
FVM_Result file_host(FVM_Context *context, FVM_Object *self, const FVM_AVM1FileRequest *request, void *userdata)
{
    Trace &trace = *static_cast<Trace *>(userdata);
    if (request->operation == FVM_AVM1_FILE_UPLOAD)
    {
        check(request->selection == trace.expected_selection && !std::strcmp(request->url, "https://example.test/upload"),
            "upload a host selection");
    }
    else if (request->operation == FVM_AVM1_FILE_DOWNLOAD)
    {
        check(!request->selection && !std::strcmp(request->name, "out.txt"), "pass the download basename");
    }
    else if (request->operation == FVM_AVM1_FILE_CANCEL)
    {
        check(request->serial == trace.serial, "cancel the latest serial");
        ++trace.cancelled;
    }
    else if (request->operation == FVM_AVM1_FILE_BROWSE_LIST)
    {
        check(fvm_avm1_file_list_select(context, self, request->serial, 0, 0) == FVM_INVALID_ARGUMENT,
            "prevent synchronous multi-file completion");
    }
    const FVM_AVM1FileUpdate update = {FVM_AVM1_FILE_CANCELLED, 0, 0, 0, 0, 0, 0};
    check(fvm_avm1_file_update(context, self, request->serial, &update) == FVM_INVALID_ARGUMENT,
        "prevent synchronous host completion");
    trace.serial = request->serial;
    return FVM_OK;
}


/* EN: Record a chooser listener notification. / RU: Сохранить событие выбора. */
FVM_Result on_select(FVM_Context *, FVM_Object *, unsigned int argc, const FVM_Value *args, FVM_Value *, void *data)
{
    Trace &trace = *static_cast<Trace *>(data);
    check(argc == 1 && args[0].type == FVM_VALUE_OBJECT, "onSelect carries the target");
    ++trace.selects;
    return FVM_OK;
}


/* EN: Record a successful transfer notification. / RU: Сохранить завершение передачи. */
FVM_Result on_complete(FVM_Context *, FVM_Object *, unsigned int argc, const FVM_Value *args, FVM_Value *, void *data)
{
    Trace &trace = *static_cast<Trace *>(data);
    check(argc == 1 && args[0].type == FVM_VALUE_OBJECT, "onComplete carries the target");
    ++trace.completed;
    return FVM_OK;
}


/* EN: Test availability, host authorization, rooted callbacks and rebinding.
 * RU: Проверить доступность, разрешения, корни и замену контейнера. */
void external_case(FVM_Context *context, FVM_Object *flash)
{
    Trace trace;
    FVM_Object *api = property(context, property(context, flash, "external"), "ExternalInterface");
    FVM_Value result;
    check(fvm_object_get(context, api, "available", &result) == FVM_OK &&
        result.type == FVM_VALUE_BOOLEAN && !result.boolean, "unbound interface is unavailable");

    check(fvm_avm1_set_external_host(context, external_host, 0) == FVM_OK, "bind the external container");
    check(fvm_object_get(context, api, "available", &result) == FVM_OK && result.boolean, "bound interface is available");
    FVM_Value args[] = {text("echo"), text("container result")};
    result = call(context, api, "call", 2, args);
    check(result.type == FVM_VALUE_STRING && !std::strcmp(result.string, "container result"), "preserve host result");
    args[0] = text("denied");
    check(call(context, api, "call", 1, args).type == FVM_VALUE_NULL, "deny unknown container operation");

    FVM_Object *handler = 0;
    check(fvm_object_create(context, &trace.receiver) == FVM_OK &&
        fvm_function_create_native(context, script_callback, &trace, 0, &handler) == FVM_OK, "prepare script callback");
    FVM_Value registration[] = {text("denied"), object(trace.receiver), object(handler)};
    check(!call(context, api, "addCallback", 3, registration).boolean, "deny unapproved callback name");
    registration[0] = text("callback");
    check(call(context, api, "addCallback", 3, registration).boolean, "register approved callback");
    check(fvm_gc_collect(context, 0) == FVM_OK, "collect with a retained script callback");
    FVM_Value parameter = text("script result");
    check(fvm_avm1_external_invoke(context, "callback", 1, &parameter, &result) == FVM_OK &&
        result.type == FVM_VALUE_STRING && !std::strcmp(result.string, "script result"), "invoke callback after GC");
    check(fvm_avm1_set_external_host(context, 0, 0) == FVM_OK &&
        fvm_avm1_external_invoke(context, "callback", 1, &parameter, &result) == FVM_NOT_FOUND, "clear old callbacks");
}


/* EN: Exercise the chooser, upload, download, listener data and serial fencing.
 * RU: Проверить диалог, отправку, загрузку, события и защиту номеров запросов. */
void file_case(FVM_Context *context, FVM_Object *flash)
{
    Trace trace;
    FVM_Object *klass = property(context, property(context, flash, "net"), "FileReference");
    FVM_Object *file = 0, *listener = 0;
    check(fvm_function_construct(context, klass, 0, 0, &file) == FVM_OK &&
        fvm_object_create(context, &listener) == FVM_OK, "construct FileReference and listener");
    FVM_Value result;
    const char *fields[] = {"name", "size", "type", "creationDate", "modificationDate", "creator"};
    for (unsigned int index = 0; index < sizeof(fields) / sizeof(fields[0]); ++index)
    {
        check(fvm_object_get(context, file, fields[index], &result) == FVM_OK &&
            result.type == FVM_VALUE_UNDEFINED, "metadata is undefined before the first selection");
    }
    check(!call(context, file, "browse").boolean, "no chooser before explicit host binding");
    check(fvm_object_define_method_rooted(context, listener, "onSelect", on_select, &trace, 0) == FVM_OK &&
        fvm_object_define_method_rooted(context, listener, "onComplete", on_complete, &trace, 0) == FVM_OK &&
        fvm_avm1_set_file_host(context, file_host, &trace) == FVM_OK, "bind file host and listener");
    const FVM_Value observer = object(listener);
    check(call(context, file, "addListener", 1, &observer).boolean, "add file listener");

    FVM_Value upload = text("https://example.test/upload");
    check(!call(context, file, "upload", 1, &upload).boolean, "require user selection before upload");
    check(call(context, file, "browse").boolean && trace.serial, "queue a file chooser");
    FVM_AVM1FileUpdate update = {FVM_AVM1_FILE_SELECTED, 41, "in.txt", ".txt", 0, 17, 0};
    const unsigned long selection = trace.serial;
    check(fvm_avm1_file_update(context, file, selection, &update) == FVM_OK && trace.selects == 1,
        "deliver the user selection");
    check(fvm_object_get(context, file, "size", &result) == FVM_OK && result.number == 17, "report selected size");
    check(fvm_object_get(context, file, "name", &result) == FVM_OK &&
        result.type == FVM_VALUE_STRING && !std::strcmp(result.string, "in.txt"), "report selected name");
    check(fvm_avm1_file_update(context, file, selection, &update) == FVM_NOT_FOUND, "reject a repeated selection");

    check(call(context, file, "upload", 1, &upload).boolean, "queue selected upload");
    const unsigned long sent = trace.serial;
    update.event = FVM_AVM1_FILE_COMPLETED;
    check(fvm_avm1_file_update(context, file, sent, &update) == FVM_OK && trace.completed == 1, "complete upload");

    FVM_Value download[] = {text("https://example.test/download"), text("dir/out.txt")};
    check(!call(context, file, "download", 2, download).boolean, "reject script path as a destination name");
    download[1] = text("out.txt");
    check(call(context, file, "download", 2, download).boolean, "queue a download");
    const unsigned long stopped = trace.serial;
    call(context, file, "cancel");
    check(trace.cancelled == 1 && fvm_avm1_file_update(context, file, stopped, &update) == FVM_NOT_FOUND,
        "cancel and fence late completion");
    check(call(context, file, "download", 2, download).boolean, "queue accepted download");
    const unsigned long saved = trace.serial;
    update.event = FVM_AVM1_FILE_SELECTED;
    update.selection = 51;
    update.name = "out.txt";
    check(fvm_avm1_file_update(context, file, saved, &update) == FVM_OK, "deliver save destination");
    update.event = FVM_AVM1_FILE_COMPLETED;
    check(fvm_avm1_file_update(context, file, saved, &update) == FVM_OK &&
        !call(context, file, "upload", 1, &upload).boolean, "a save destination does not authorize an upload");
    check(call(context, file, "browse").boolean, "queue chooser before rebinding");
    check(fvm_avm1_set_file_host(context, file_host, &trace) == FVM_OK &&
        fvm_avm1_file_update(context, file, trace.serial, &update) == FVM_NOT_FOUND, "fence old host requests");
}


/* [GC:] EN: Exercise multiple selections, file metadata, reuse and stale-token fencing.
 * RU: Проверить множественный выбор, метаданные и защиту устаревших меток. */
void list_case(FVM_Context *context, FVM_Object *flash)
{
    Trace trace;
    FVM_Object *net = property(context, flash, "net");
    FVM_Object *klass = property(context, net, "FileReferenceList");
    unsigned char *serialized = 0;
    size_t size = 0;
    const FVM_Value source = object(klass);
    FVM_Value copy;
    check(fvm_value_serialize(context, &source, &serialized, &size) == FVM_OK &&
        fvm_value_deserialize(context, serialized, size, &copy) == FVM_OK && copy.type == FVM_VALUE_OBJECT,
        "transport file chooser class with captured builtin classes");
    fvm_serialized_free(serialized);
    FVM_Object *list = 0, *listener = 0;
    check(fvm_function_construct(context, copy.object, 0, 0, &list) == FVM_OK &&
        fvm_gc_pin(context, list) == FVM_OK &&
        fvm_object_create(context, &listener) == FVM_OK, "construct FileReferenceList and listener");
    FVM_Value result;
    FVM_Object *empty = property(context, list, "fileList");
    check(fvm_object_get(context, empty, "length", &result) == FVM_OK && result.number == 0,
        "empty file array before selection");
    check(fvm_object_define_method_rooted(context, listener, "onSelect", on_select, &trace, 0) == FVM_OK &&
        fvm_avm1_set_file_host(context, file_host, &trace) == FVM_OK, "bind the multi-file chooser");
    const FVM_Value observer = object(listener);
    check(call(context, list, "addListener", 1, &observer).boolean &&
        call(context, list, "browse").boolean, "queue a FileReferenceList browse");
    check(!call(context, list, "browse").boolean, "one active request per list");

    FVM_AVM1FileSelection entries[] = {
        {41, "first.txt", ".txt", 0, 7, FVM_AVM1_FILE_HAS_CREATION_DATE, 12345, 0},
        {42, "sub/second.txt", ".txt", "TEST", 16, FVM_AVM1_FILE_HAS_MODIFICATION_DATE, 0, 54321}
    };
    const unsigned long chosen = trace.serial;
    check(fvm_avm1_file_list_select(context, list, chosen, entries, 2) == FVM_INVALID_ARGUMENT &&
        property(context, list, "fileList") == empty &&
        !trace.selects, "invalid entry must not expose a partial array");
    entries[1].name = "second.txt";
    check(fvm_avm1_file_list_select(context, list, chosen, entries, 2) == FVM_OK && trace.selects == 1 &&
        fvm_gc_collect(context, 0) == FVM_OK, "publish and retain a complete selection");
    FVM_Object *array = property(context, list, "fileList");
    check(fvm_object_get(context, array, "length", &result) == FVM_OK && result.number == 2, "visible array length");
    check(fvm_table_get_index(context, array, 0, &result) == FVM_OK && result.type == FVM_VALUE_OBJECT,
        "read the first selected FileReference");
    FVM_Object *first = result.object;
    check(call(context, property(context, first, "creationDate"), "getTime").number == 12345, "first creation date");
    check(fvm_table_get_index(context, array, 1, &result) == FVM_OK && result.type == FVM_VALUE_OBJECT &&
        result.object != first, "read the second selected FileReference");
    FVM_Object *second = result.object;
    check(call(context, property(context, second, "modificationDate"), "getTime").number == 54321,
        "second modification date");
    check(fvm_object_get(context, second, "creator", &result) == FVM_OK && result.type == FVM_VALUE_STRING &&
        !std::strcmp(result.string, "TEST"), "retain creator code");
    const FVM_Value url = text("https://example.test/upload");
    trace.expected_selection = 42;
    check(call(context, second, "upload", 1, &url).boolean, "upload the second independent selection");
    call(context, second, "cancel");
    check(fvm_avm1_file_list_select(context, list, chosen, entries, 2) == FVM_NOT_FOUND,
        "fence repeated chooser result");
    check(call(context, list, "browse").boolean &&
        fvm_avm1_file_list_select(context, list, trace.serial, 0, 0) == FVM_OK &&
        property(context, list, "fileList") == array, "keep previous published files when cancelled");
    check(fvm_avm1_set_file_host(context, 0, 0) == FVM_OK &&
        !call(context, first, "upload", 1, &url).boolean, "fence selections after rebinding");
    check(fvm_avm1_set_file_host(context, file_host, &trace) == FVM_OK &&
        call(context, list, "browse").boolean && fvm_load_memory(context, swf7, sizeof(swf7)) == FVM_OK &&
        fvm_avm1_file_list_select(context, list, trace.serial, entries, 2) == FVM_OK && trace.selects == 2,
        "finish an approved request under a legacy root");
    check(fvm_avm1_set_file_host(context, 0, 0) == FVM_OK && fvm_gc_unpin(context, list) == FVM_OK,
        "release the chooser test host and receiver");
}


/* EN: Verify that the SWF 7 profile hides the two SWF 8 namespaces.
 * RU: Проверить, что профиль SWF 7 скрывает два пространства SWF 8. */
void legacy_case(FVM_Runtime *runtime)
{
    FVM_Context *context = 0;
    check(fvm_context_create(runtime, &context) == FVM_OK && fvm_load_memory(context, swf7, sizeof(swf7)) == FVM_OK &&
        fvm_standard_install(context) == FVM_OK, "load a SWF 7 movie");
    FVM_Value flash, value;
    check(fvm_get_global(context, "flash", &flash) == FVM_OK && flash.type == FVM_VALUE_OBJECT, "get legacy flash");
    check(fvm_object_get(context, flash.object, "external", &value) == FVM_OK && value.type == FVM_VALUE_UNDEFINED,
        "hide ExternalInterface before SWF 8");
    check(fvm_object_get(context, flash.object, "net", &value) == FVM_OK && value.type == FVM_VALUE_UNDEFINED,
        "hide FileReference before SWF 8");
    fvm_context_destroy(context);
}
}


/* EN: Initialize a standard VM and validate both host services.
 * RU: Инициализировать стандартную VM и проверить оба сервиса хоста. */
int main()
{
    FVM_Runtime *runtime = 0;
    FVM_Context *context = 0;
    FVM_Config config;
    check(fvm_config_init(&config) == FVM_OK && fvm_runtime_create(&config, &runtime) == FVM_OK &&
        fvm_context_create(runtime, &context) == FVM_OK && fvm_standard_install(context) == FVM_OK, "start VM");
    FVM_Value flash;
    check(fvm_get_global(context, "flash", &flash) == FVM_OK && flash.type == FVM_VALUE_OBJECT, "load flash namespace");
    external_case(context, flash.object);
    file_case(context, flash.object);
    list_case(context, flash.object);
    fvm_context_destroy(context);
    legacy_case(runtime);
    fvm_runtime_destroy(runtime);
    return 0;
}
