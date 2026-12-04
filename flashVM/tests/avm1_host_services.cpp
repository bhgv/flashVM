/* Copyright (c) 2026 bhgv
 * EN: Exercise SWF8 container methods through the explicit owner-thread host APIs.
 * RU: Проверить методы контейнера SWF8 через явные API потока-владельца.
 */
#include "flashvm/avm1_external.h"
#include "flashvm/avm1_file_reference.h"
#include "flashvm/function.h"
#include "flashvm/gc.h"
#include "flashvm/standard.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace
{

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


    /* EN: Start before host traffic. / RU: Начать до первых запросов. */
    Trace() : receiver(0), serial(0), selects(0), completed(0), cancelled(0)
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
        check(request->selection == 41 && !std::strcmp(request->url, "https://example.test/upload"),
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
    FVM_Value result;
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
    check(call(context, file, "browse").boolean, "queue chooser before rebinding");
    check(fvm_avm1_set_file_host(context, file_host, &trace) == FVM_OK &&
        fvm_avm1_file_update(context, file, trace.serial, &update) == FVM_NOT_FOUND, "fence old host requests");
}


/* EN: Verify that the SWF 7 profile hides the two SWF 8 namespaces.
 * RU: Проверить, что профиль SWF 7 скрывает два пространства SWF 8. */
void legacy_case(FVM_Runtime *runtime)
{
    FVM_Context *context = 0;
    const unsigned char movie[] = {'F', 'W', 'S', 7, 18, 0, 0, 0, 8, 0, 0, 12, 1, 0, 0x40, 0, 0, 0};
    check(fvm_context_create(runtime, &context) == FVM_OK && fvm_load_memory(context, movie, sizeof(movie)) == FVM_OK &&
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
    fvm_context_destroy(context);
    legacy_case(runtime);
    fvm_runtime_destroy(runtime);
    return 0;
}
