/* Copyright (c) 2026 bhgv
 * [GC:] EN: Exercise AVM2 ByteArray edits through an issued FRE Function,
 * including exact frame budgets, alias handles and abnormal returns.
 * RU: Проверить правку ByteArray AVM2 через выданную функцию FRE, включая
 * границы бюджета, разные токены одного массива и аварийные возвраты.
 */
#include "native_module/guest.hpp"
#include "../ports/thread_port.h"
#include "../src/avm2/byte_array_shared.hpp"
#include "../src/capi/fre_values_private.hpp"
#include "../src/core/object_root_scope.hpp"
#include "../src/standard/movieclip_storage.hpp"
#include "flashvm/air.h"
#include "flashvm/execution_mode.h"
#include "flashvm/fre.h"
#include "flashvm/function.h"
#include "flashvm/gc.h"
#include "flashvm/jit.h"
#include <cstdio>

#define CHECK(test) do { if (!(test)) { std::fprintf(stderr, "FRE bytes %d: %s\n", __LINE__, #test); return false; } } while (0)

namespace
{
using fvm_movieclip_storage::object;


enum Action
{
    Edit,          /* Regular callback / Обычный вызов. */
    Abandon,       /* Unpaired return / Возврат без освобождения. */
    Throw,         /* Exceptional exit / Исключение. */
    Resized,       /* Host changed the size / Хост изменил размер. */
    Committed,     /* Throw after release / Исключение после записи. */
    Empty,         /* Zero-length view / Пустое представление. */
    Restricted,    /* No public storage / Закрытое хранилище. */
    Budget,        /* Exactly enough space / Ровно в бюджете. */
    TooLarge       /* One extra byte / Превышение на байт. */
};


struct Probe
{
    Action action;       /* Callback scenario / Сценарий вызова. */
    FREObject stale;     /* Token from previous invocation / Токен прошлого вызова. */
    FREContext context;  /* For status from worker / Для уведомлений из Worker. */
    ByteArray *storage;  /* Test-only host access / Доступ хоста только для теста. */
    bool valid;          /* Callback observations / Результаты проверок. */
    bool isolated;       /* Other thread denied / Запрет для другого потока. */
};

Probe probe;             /* Single test owner / Один владелец. */
const size_t extent = 4; /* Test payload in bytes / Размер данных в байтах. */


/* EN: Probe the live token from another thread. Never access the view.
 * RU: Проверить токен из другого потока без доступа к представлению. */
void foreign(void *data)
{
    Probe *test = static_cast<Probe *>(data);
    FREByteArray view = {17, 0};
    const uint8_t sample[] = "worker";
    test->isolated = FREDispatchStatusEventAsync(test->context, sample, sample) == FRE_OK &&
        FREAcquireByteArray(test->stale, &view) == FRE_WRONG_THREAD &&
        view.length == 17 && !view.bytes && FREReleaseByteArray(test->stale) == FRE_WRONG_THREAD;
}


/* EN: Check the exclusive interval for ctx and its acquired object. Include
 * integer, string, native-data, script-data and outbound status operations.
 * RU: Проверить запреты захвата object в ctx для чисел, строк, нативных
 * данных, данных скрипта и отправки уведомлений. */
bool exclusive(FREContext ctx, FREObject token)
{
    FREObjectType kind = FRE_TYPE_NULL;
    FREObject untouched = token;
    FREByteArray other = {17, 0};
    void *data = token;
    double number = 1;
    int32_t integer = 2;
    uint32_t length = 3;
    const uint8_t sample[] = "edit";
    const uint8_t *text = sample;
    CHECK(FREAcquireByteArray(token, &other) == FRE_ILLEGAL_STATE && other.length == 17 && !other.bytes);
    CHECK(FREGetObjectType(token, &kind) == FRE_ILLEGAL_STATE && kind == FRE_TYPE_NULL);
    CHECK(FREGetObjectAsInt32(token, &integer) == FRE_ILLEGAL_STATE && integer == 2);
    CHECK(FREGetObjectAsDouble(token, &number) == FRE_ILLEGAL_STATE && number == 1);
    CHECK(FREGetObjectAsUTF8(token, &length, &text) == FRE_ILLEGAL_STATE && length == 3 && text == sample);
    CHECK(FRENewObjectFromInt32(1, &untouched) == FRE_ILLEGAL_STATE && untouched == token);
    CHECK(FRENewObjectFromBool(1, &untouched) == FRE_ILLEGAL_STATE && untouched == token);
    CHECK(FRENewObjectFromUTF8(sizeof(sample), sample, &untouched) == FRE_ILLEGAL_STATE && untouched == token);
    CHECK(FREGetContextNativeData(ctx, &data) == FRE_ILLEGAL_STATE && data == token);
    CHECK(FRESetContextNativeData(ctx, 0) == FRE_ILLEGAL_STATE);
    CHECK(FREGetContextActionScriptData(ctx, &untouched) == FRE_ILLEGAL_STATE && untouched == token);
    CHECK(FRESetContextActionScriptData(ctx, 0) == FRE_ILLEGAL_STATE);
    CHECK(FREDispatchStatusEventAsync(ctx, sample, sample) == FRE_ILLEGAL_STATE);
    probe.context = ctx;
    FVM_PortThread *thread = fvm_port_thread_start(foreign, &probe);
    CHECK(thread);
    fvm_port_thread_join(thread);
    CHECK(probe.isolated);
    return true;
}


/* EN: Verify argc arguments of ctx, edit only the staged bytes and check
 * the adapter uses the original extent even when descriptor fields change.
 * RU: Проверить argc аргументов ctx, изменить копию и убедиться, что
 * подмена полей дескриптора не меняет исходную длину или адрес. */
bool exercise(FREContext ctx, uint32_t argc, FREObject argv[])
{
    CHECK(argc >= 1);
    FREByteArray view = {17, 0};
    FREObjectType type;
    CHECK(FREGetObjectType(argv[0], &type) == FRE_OK && type == FRE_TYPE_BYTEARRAY);
    CHECK(FREAcquireByteArray(argv[0], 0) == FRE_INVALID_ARGUMENT);
    CHECK(FREAcquireByteArray(0, &view) == FRE_TYPE_MISMATCH);
    CHECK(FREReleaseByteArray(0) == FRE_TYPE_MISMATCH);
    CHECK(FREReleaseByteArray(argv[0]) == FRE_ILLEGAL_STATE);
    if (probe.stale)
    {
        CHECK(FREAcquireByteArray(probe.stale, &view) == FRE_INVALID_OBJECT);
        CHECK(FREReleaseByteArray(probe.stale) == FRE_INVALID_OBJECT);
    }
    probe.stale = argv[0];
    if (probe.action == TooLarge || probe.action == Restricted)
    {
        const FREResult expected = probe.action == TooLarge ? FRE_INSUFFICIENT_MEMORY : FRE_ILLEGAL_STATE;
        CHECK(FREAcquireByteArray(argv[0], &view) == expected && view.length == 17 && !view.bytes);
        return true;
    }
    CHECK(FREAcquireByteArray(argv[0], &view) == FRE_OK);
    if (probe.action == Empty)
    {
        CHECK(!view.length && !view.bytes && FREReleaseByteArray(argv[0]) == FRE_OK);
        return true;
    }
    CHECK(view.length == extent && view.bytes);
    if (probe.action == Throw || probe.action == Abandon)
    {
        view.bytes[0] = 77;
        return true;
    }
    if (probe.action == Resized)
    {
        view.bytes[0] = 77;
        probe.storage->data.push_back(4);
        CHECK(FREReleaseByteArray(argv[0]) == FRE_ILLEGAL_STATE);
        return true;
    }
    if (probe.action == Committed)
    {
        view.bytes[0] = 77;
        CHECK(FREReleaseByteArray(argv[0]) == FRE_OK);
        return true;
    }
    if (probe.action == Edit)
    {
        CHECK(exclusive(ctx, argv[0]));
        if (argc > 1)
        {
            CHECK(argv[0] != argv[1] && FREReleaseByteArray(argv[1]) == FRE_ILLEGAL_STATE);
        }
    }
    view.bytes[0] = 255;
    view.bytes[1] = 0;
    view.bytes[extent - 1] = 42;
    view.bytes = 0;
    view.length = 99;
    CHECK(FREReleaseByteArray(argv[0]) == FRE_OK);
    CHECK(FREReleaseByteArray(argv[0]) == FRE_ILLEGAL_STATE);
    const FREObject next = argc > 1 ? argv[1] : argv[0];
    CHECK(FREAcquireByteArray(next, &view) == FRE_OK && view.length == extent);
    CHECK(view.bytes[0] == 255 && !view.bytes[1] && view.bytes[2] == 9 && view.bytes[extent - 1] == 42);
    CHECK(FREReleaseByteArray(next) == FRE_OK);
    if (probe.action == Edit)
    {
        FREObject saved = argv[0];
        CHECK(FRESetContextActionScriptData(ctx, argv[0]) == FRE_OK);
        CHECK(FREGetContextActionScriptData(ctx, &saved) == FRE_OK && saved && saved != argv[0]);
        CHECK(FRESetContextActionScriptData(ctx, 0) == FRE_OK);
        CHECK(FREAcquireByteArray(saved, &view) == FRE_OK && view.bytes[0] == 255);
        CHECK(FREReleaseByteArray(saved) == FRE_OK);
        CHECK(FREGetContextActionScriptData(ctx, &saved) == FRE_OK && !saved);
    }
    return true;
}


/* EN: Return the original argument token, or throw while holding a view.
 * RU: Вернуть исходный токен либо выбросить исключение во время захвата. */
FREObject edit(FREContext ctx, void *, uint32_t argc, FREObject argv[])
{
    probe.valid = exercise(ctx, argc, argv);
    if (probe.action == Throw || probe.action == Committed)
    {
        throw 1;
    }
    return probe.valid ? argv[0] : 0;
}


/* EN: Publish the only function in table with count one. No context data.
 * RU: Выдать таблицу table с одной функцией через count. Без данных контекста. */
void publish(void *, const uint8_t *, FREContext, uint32_t *count, const FRENamedFunction **table)
{
    static const FRENamedFunction entry = {reinterpret_cast<const uint8_t *>("edit"), 0, edit};
    *count = 1;
    *table = &entry;
}


/* EN: Provide init, with no extension data or finalizer.
 * RU: Установить init без данных расширения и финализатора. */
void initialize(void **data, FREContextInitializer *init, FREContextFinalizer *finish)
{
    *data = 0;
    *init = publish;
    *finish = 0;
}


/* [GC:] EN: Use a precise private-call budget on owner. Root the operand
 * explicitly because this boundary check bypasses the common Function entry.
 * RU: Задать точный бюджет прямого вызова owner. Удерживать аргумент явно,
 * так как проверка границы проходит без общего входа Function. */
bool limit(FVM_Context *owner)
{
    FVM_Value input;
    FVM_Value out;
    CHECK(new_byte_array(owner, 3, input) == FVM_OK);
    FVM_ObjectRootScope root(owner, input.object);
    ByteArray *bytes = byte_array(owner, input);
    CHECK(bytes);
    bytes->data.resize(extent);
    bytes->data[2] = 9;
    probe.action = Budget;
    CHECK(fvm_fre_invoke(owner, &probe, edit, 0, 1, &input, &out) == FVM_OK && probe.valid);
    CHECK(out.type == FVM_VALUE_OBJECT && out.object == input.object);
    bytes->data.push_back(1);
    probe.action = TooLarge;
    CHECK(fvm_fre_invoke(owner, &probe, edit, 0, 1, &input, &out) == FVM_OK && probe.valid);
    return true;
}


/* [GC:] EN: Run an AIR guest in mode with a real ByteArray. Test aliasing,
 * reset after failure, stream exclusion, worker attachment and revocation.
 * RU: Запустить гостя AIR в режиме mode с настоящим ByteArray. Проверить
 * синонимы, восстановление, отказы для потоков и Worker, отзыв функции. */
bool run(FVM_Context *owner, FVM_ExecutionMode mode)
{
    const avm2_test::Bytes movie = film(51);
    FVM_Object *root = 0;
    CHECK(fvm_execution_set_mode(owner, mode, 0) == FVM_OK);
    CHECK(fvm_air_load_memory(owner, FVM_AIR_51, &movie[0], movie.size()) == FVM_OK);
    CHECK(fvm_standard_install(owner) == FVM_OK && fvm_swf_root(owner, &root) == FVM_OK);
    CHECK(fvm_movieclip_advance(owner, root, 1) == FVM_OK);
    FVM_FREExtension *extension = 0;
    FVM_FREContext *instance = 0;
    FVM_Object *fn = 0;
    CHECK(fvm_fre_extension_open(owner, initialize, 0, &extension) == FVM_OK);
    CHECK(fvm_fre_context_create(extension, 0, &instance) == FVM_OK);
    CHECK(fvm_fre_context_function(instance, "edit", 4, &fn) == FVM_OK);
    FVM_Value args[4];
    args[0] = object(fn);
    fvm_value_undefined(args + 1);
    CHECK(new_byte_array(owner, 3, args[2]) == FVM_OK);
    FVM_ObjectRootScope retained(owner, args[2].object);
    args[3] = args[2];
    ByteArray *bytes = byte_array(owner, args[2]);
    CHECK(bytes);
    bytes->position = 8;
    bytes->little = true;
    FVM_Value out;
    probe.action = Empty;
    CHECK(guest(root, Direct, args, out) == FVM_OK && probe.valid && out.object == args[2].object);
    bytes->data.resize(extent);
    bytes->data[2] = 9;
    probe.action = Edit;
    CHECK(guest(root, Direct, args, out) == FVM_OK && probe.valid && out.object == args[2].object);
    CHECK(bytes->data[0] == 255 && !bytes->data[1] && bytes->data[2] == 9 && bytes->data[3] == 42);
    CHECK(bytes->data.size() == extent && bytes->position == 8 && bytes->little && bytes->encoding == 3);
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    CHECK(fvm_execution_get_stats(owner, &stats) == FVM_OK);
    CHECK(mode == FVM_EXECUTION_JIT ? stats.native_entries && !stats.fallbacks :
        stats.interpreter_entries && !stats.native_entries);
    for (unsigned i = 0; i < 2; ++i)
    {
        probe.action = i ? Throw : Abandon;
        CHECK(fvm_function_invoke(owner, fn, 0, 1, args + 2, &out) == FVM_ERROR && probe.valid);
        CHECK(bytes->data[0] == 255);
        FREByteArray view;
        CHECK(FREAcquireByteArray(probe.stale, &view) == FRE_WRONG_THREAD);
        CHECK(FREReleaseByteArray(probe.stale) == FRE_WRONG_THREAD);
        probe.action = Edit;
        CHECK(fvm_function_invoke(owner, fn, 0, 2, args + 2, &out) == FVM_OK && probe.valid);
    }
    probe.action = Resized;
    probe.storage = bytes;
    CHECK(fvm_function_invoke(owner, fn, 0, 1, args + 2, &out) == FVM_ERROR && probe.valid);
    CHECK(bytes->data.size() == extent + 1 && bytes->data[0] == 255 && bytes->data[extent] == 4);
    probe.storage = 0;
    bytes->data.resize(extent);
    probe.action = Committed;
    CHECK(fvm_function_invoke(owner, fn, 0, 1, args + 2, &out) == FVM_ERROR && probe.valid);
    CHECK(bytes->data[0] == 77);
    probe.action = Restricted;
    bytes->read_end = 2;
    CHECK(fvm_function_invoke(owner, fn, 0, 1, args + 2, &out) == FVM_OK && probe.valid);
    bytes->read_end = static_cast<size_t>(-1);
    bytes->data.clear();
    SharedByteArena *arena = new SharedByteArena(4096);
    fvm_avm2::Bytes shared;
    shared.push_back(71);
    size_t slot = 0;
    CHECK(arena->ready() && arena->publish(shared, false, slot) == FVM_OK);
    CHECK(bytes->attach_shared(*arena, slot) == FVM_OK);
    arena->release(); /* Published slot / Опубликованный слот. */
    arena->release(); /* Creator, leaving the facade / Создатель, остаётся привязка. */
    CHECK(fvm_function_invoke(owner, fn, 0, 1, args + 2, &out) == FVM_OK && probe.valid);
    CHECK(fvm_gc_pin(owner, fn) == FVM_OK && fvm_fre_context_dispose(instance) == FVM_OK);
    CHECK(fvm_function_invoke(owner, fn, 0, 1, args + 2, &out) == FVM_NOT_FOUND);
    CHECK(fvm_gc_unpin(owner, fn) == FVM_OK);
    CHECK(fvm_fre_extension_close(extension) == FVM_OK);
    return true;
}
}


/* EN: Use separate VMs for the boundary and both execution engines.
 * RU: Выделить независимые VM для проверки бюджета и обоих движков. */
int main()
{
    for (unsigned int i = 0; i < 3; ++i)
    {
        if (i == 2 && !fvm_jit_available())
        {
            continue;
        }
        FVM_Config config;
        FVM_Runtime *runtime = 0;
        FVM_Context *owner = 0;
        if (fvm_config_init(&config) != FVM_OK)
        {
            return 1;
        }
        if (!i)
        {
            config.memory_limit_bytes = sizeof(FREObject) + sizeof(FVM_Value) + extent;
        }
        if (fvm_runtime_create(&config, &runtime) != FVM_OK || fvm_context_create(runtime, &owner) != FVM_OK)
        {
            return 1;
        }
        const bool ok = i ? run(owner, i == 1 ? FVM_EXECUTION_INTERPRETER : FVM_EXECUTION_JIT) : limit(owner);
        fvm_context_destroy(owner);
        fvm_runtime_destroy(runtime);
        std::printf("FRE ByteArray %s %s\n", !i ? "budget" : i == 1 ? "interpreter" : "JIT", ok ? "PASS" : "FAIL");
        if (!ok)
        {
            return 1;
        }
    }
    return 0;
}
