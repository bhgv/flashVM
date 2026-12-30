/* Copyright (c) 2026 bhgv
 * [GC:] EN: Exercise a copied FRE ActionScript slot through the public host API.
 * Run on one thread with traced strings, including rollback and detached cleanup.
 * RU: Проверить копируемый слот ActionScript через открытый API хоста FRE.
 * Один поток, трассировка строк, откат и очистка после уничтожения VM.
 */
#include "flashvm/fre.h"
#include "flashvm/function.h"
#include "flashvm/gc.h"
#include <cstdio>
#include <cstring>

/* EN: Keep failures visible in release tests. RU: Проверять и в релизных тестах. */
#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "FRE script data %d: %s\n", __LINE__, #x); return false; } } while (0)

namespace
{
const char seed[] = "a\0\xd0\x91";        /* Initial String / Исходная строка. */
const char payload[] = "\0b\0\0\xc3\xa9\0"; /* Includes trailing data zero / Ноль перед терминатором. */


/* EN: One native slot remains independent of the copied ActionScript primitive.
 * RU: Нативный слот не зависит от скопированного примитива ActionScript. */
struct Slot
{
    FREContext token;    /* Context identity / Идентификатор контекста. */
    FREObject stale;     /* Last non-null handle, for rejection only / Старый дескриптор для отказа. */
    unsigned int starts; /* Initializer count / Число запусков. */
    unsigned int ends;   /* Finalizer count / Число завершений. */
};

Slot first, second, rejected; /* Two live contexts and a rollback / Два контекста и откат. */
Slot *next_slot = 0;          /* Requested initialization / Запрошенная инициализация. */
bool passed = true;           /* Callback checks / Проверки из обработчиков. */


/* EN: No handle scope may leak between callbacks or into extension hooks.
 * RU: Между вызовами и в обработчиках расширения нет активного кадра значений. */
bool outside()
{
    FREObject out = &first;
    FREObjectType type;
    CHECK(FREGetContextActionScriptData(first.token, &out) == FRE_WRONG_THREAD && out == &first);
    CHECK(FRESetContextActionScriptData(first.token, 0) == FRE_WRONG_THREAD);
    CHECK(FREGetContextActionScriptData(0, 0) == FRE_WRONG_THREAD);
    CHECK(FREGetObjectType(0, &type) == FRE_WRONG_THREAD);
    CHECK(FRENewObjectFromBool(1, &out) == FRE_WRONG_THREAD && out == &first);
    return true;
}


/* EN: Reject foreign contexts and old object handles without writing outputs
 * or disturbing the current value. The caller checks the value next.
 * RU: Отклонить чужой контекст и старые токены без изменения результата
 * и текущего значения. Сразу после этого вызывающий проверит сам слот. */
bool guards(FREContext ctx, Slot *slot)
{
    void *state = 0;
    CHECK(ctx && slot && slot->token == ctx);
    CHECK(FREGetContextNativeData(ctx, &state) == FRE_OK && state == slot);
    FREObject out = slot;
    CHECK(FREGetContextActionScriptData(ctx, 0) == FRE_INVALID_ARGUMENT);
    CHECK(FREGetContextActionScriptData(0, &out) == FRE_INVALID_ARGUMENT && out == slot);
    CHECK(FRESetContextActionScriptData(0, 0) == FRE_INVALID_ARGUMENT);
    CHECK(FRESetContextActionScriptData(ctx, ctx) == FRE_INVALID_OBJECT);
    CHECK(FRESetContextActionScriptData(ctx, &out) == FRE_INVALID_OBJECT);
    Slot *other = slot == &first ? &second : &first;
    if (other->token)
    {
        CHECK(other->token != ctx);
        CHECK(FREGetContextActionScriptData(other->token, &out) == FRE_INVALID_ARGUMENT && out == slot);
        CHECK(FRESetContextActionScriptData(other->token, 0) == FRE_INVALID_ARGUMENT);
        if (other->stale)
        {
            CHECK(FRESetContextActionScriptData(ctx, other->stale) == FRE_INVALID_OBJECT);
        }
    }
    if (slot->stale)
    {
        FREObjectType type;
        CHECK(FREGetObjectType(slot->stale, &type) == FRE_INVALID_OBJECT);
        CHECK(FRESetContextActionScriptData(ctx, slot->stale) == FRE_INVALID_OBJECT);
    }
    return true;
}


/* EN: Read twice into distinct handles. Null needs no allocation.
 * RU: Дважды прочитать в разные дескрипторы. Для null выделение не нужно. */
bool read_slot(FREContext ctx, Slot *slot, FREObject *out)
{
    FREObject again = slot;
    CHECK(FREGetContextActionScriptData(ctx, out) == FRE_OK);
    CHECK(FREGetContextActionScriptData(ctx, &again) == FRE_OK);
    if (*out)
    {
        CHECK(again && again != *out && *out != slot->stale && again != slot->stale);
        slot->stale = *out;
    }
    else
    {
        CHECK(!again);
    }
    return true;
}


/* EN: Compare all string bytes including the FRE terminator immediately.
 * RU: Сразу сравнить все байты строки вместе с завершающим нулём FRE. */
bool text_is(FREObject object, const char *text, size_t size)
{
    const uint8_t *bytes = 0;
    uint32_t length = 0;
    CHECK(FREGetObjectAsUTF8(object, &length, &bytes) == FRE_OK);
    CHECK(length == size && bytes && std::memcmp(bytes, text, size) == 0);
    return true;
}


/* EN: Write a borrowed argument, or return the value saved by another callback.
 * RU: Записать заимствованный аргумент или вернуть значение другого вызова. */
bool access_slot(FREContext ctx, bool write, uint32_t argc, FREObject argv[], FREObject *out)
{
    void *data = 0;
    CHECK(FREGetContextNativeData(ctx, &data) == FRE_OK);
    Slot *slot = static_cast<Slot *>(data);
    CHECK((slot == &first || slot == &second) && guards(ctx, slot));
    if (write)
    {
        CHECK(argc == 1 && argv);
        CHECK(FRESetContextActionScriptData(ctx, argv[0]) == FRE_OK);
        if (argv[0])
        {
            slot->stale = argv[0];
        }
    }
    else
    {
        CHECK(argc == 0);
    }
    CHECK(read_slot(ctx, slot, out));
    return true;
}


/* EN: Separate entry point for reads. RU: Отдельный обработчик чтения. */
FREObject get(FREContext ctx, void *, uint32_t argc, FREObject argv[])
{
    FREObject out = 0;
    passed = passed && access_slot(ctx, false, argc, argv, &out);
    return out;
}


/* EN: Write and return a fresh snapshot. RU: Записать и вернуть новую копию. */
FREObject set(FREContext ctx, void *, uint32_t argc, FREObject argv[])
{
    FREObject out = 0;
    passed = passed && access_slot(ctx, true, argc, argv, &out);
    return out;
}


/* EN: Verify the initial null and seed the slot even when publication will fail.
 * RU: Проверить начальный null и заполнить слот даже при будущем отказе. */
bool seed_slot(FREContext ctx, Slot *slot)
{
    CHECK(slot && slot->starts == 0);
    ++slot->starts;
    slot->token = ctx;
    CHECK(FRESetContextNativeData(ctx, slot) == FRE_OK && guards(ctx, slot));
    FREObject out = slot;
    CHECK(read_slot(ctx, slot, &out) && !out);
    FREObject value = 0;
    if (slot == &second)
    {
        CHECK(FRENewObjectFromDouble(2.5, &value) == FRE_OK);
    }
    else
    {
        CHECK(FRENewObjectFromUTF8(sizeof(seed), reinterpret_cast<const uint8_t *>(seed), &value) == FRE_OK);
    }
    CHECK(value && FRESetContextActionScriptData(ctx, value) == FRE_OK);
    slot->stale = value;
    CHECK(read_slot(ctx, slot, &out) && out);
    return true;
}


/* EN: A nonempty null table forces rollback after initialization.
 * RU: Ненулевой размер отсутствующей таблицы вызывает откат после инициализации. */
void start(void *, const uint8_t *, FREContext ctx, uint32_t *count, const FRENamedFunction **table)
{
    static const FRENamedFunction functions[] = {
        {reinterpret_cast<const uint8_t *>("get"), 0, get},
        {reinterpret_cast<const uint8_t *>("set"), 0, set}
    };
    passed = passed && seed_slot(ctx, next_slot);
    *count = 2;
    *table = next_slot == &rejected ? 0 : functions;
}


/* [GC:] EN: Read the last durable primitive, then create, set and clear a new one
 * in the finalizer's own frame. This also runs without an attached VM.
 * RU: Прочитать последнее значение, создать, записать и очистить новое
 * в отдельном кадре финализатора, в том числе без подключённой VM. */
bool check_finish(FREContext ctx)
{
    void *state = 0;
    CHECK(FREGetContextNativeData(ctx, &state) == FRE_OK);
    Slot *slot = static_cast<Slot *>(state);
    CHECK(slot == &first || slot == &second || slot == &rejected);
    CHECK(slot->ends == 0 && guards(ctx, slot));
    ++slot->ends;
    FREObject value = 0;
    CHECK(read_slot(ctx, slot, &value) && value);
    if (slot == &first)
    {
        CHECK(text_is(value, payload, sizeof(payload)));
    }
    else if (slot == &second)
    {
        double number = 0;
        CHECK(FREGetObjectAsDouble(value, &number) == FRE_OK && number == -4.25);
    }
    else
    {
        CHECK(text_is(value, seed, sizeof(seed)));
    }
    FREObject flag = 0;
    CHECK(FRENewObjectFromBool(1, &flag) == FRE_OK);
    CHECK(FRESetContextActionScriptData(ctx, flag) == FRE_OK);
    FREObject copy = 0;
    CHECK(read_slot(ctx, slot, &copy) && copy && copy != flag);
    CHECK(FRESetContextActionScriptData(ctx, 0) == FRE_OK);
    uint32_t bit = 0;
    CHECK(FREGetObjectAsBool(copy, &bit) == FRE_OK && bit == 1);
    CHECK(read_slot(ctx, slot, &flag) && !flag);
    CHECK(FREGetContextNativeData(ctx, &state) == FRE_OK && state == slot);
    return true;
}


/* EN: Report errors without throwing from cleanup.
 * RU: Сообщить об ошибках без исключения из финализатора. */
void finish(FREContext ctx)
{
    passed = passed && check_finish(ctx);
}


/* EN: Install context callbacks outside the value scope.
 * RU: Зарегистрировать обработчики контекста вне кадра значений. */
void initialize(void **data, FREContextInitializer *init, FREContextFinalizer *end)
{
    passed = passed && outside();
    *data = 0;
    *init = start;
    *end = finish;
}


/* EN: Extension cleanup cannot access the last context.
 * RU: Финализатор расширения не имеет доступа к последнему контексту. */
void close_extension(void *)
{
    passed = passed && outside() && first.ends == 1 && second.ends == 1 && rejected.ends == 1;
}


/* [GC:] EN: Collect before each read or write, then compare the exact result
 * while it is still valid. No borrowed VM string crosses another collection.
 * RU: Перед чтением или записью запустить сборку, сразу проверить результат.
 * Заимствованная строка VM не используется после следующей сборки. */
bool invoke(FVM_Context *owner, FVM_FREContext *ctx, bool write, const FVM_Value &expected)
{
    FVM_Object *fn = 0;
    CHECK(fvm_fre_context_function(ctx, write ? "set" : "get", 3, &fn) == FVM_OK && fn);
    CHECK(fvm_gc_collect(owner, 0) == FVM_OK);
    FVM_Value result;
    CHECK(fvm_function_invoke(owner, fn, 0, write ? 1 : 0, write ? &expected : 0, &result) == FVM_OK);
    CHECK(passed && outside() && result.type == expected.type);
    if (result.type == FVM_VALUE_NUMBER)
    {
        CHECK(result.number == expected.number);
    }
    else if (result.type == FVM_VALUE_BOOLEAN)
    {
        CHECK(result.boolean == expected.boolean);
    }
    else if (result.type == FVM_VALUE_STRING)
    {
        const size_t size = fvm_value_string_size(&expected);
        CHECK(fvm_value_string_size(&result) == size && result.string);
        CHECK(std::memcmp(result.string, expected.string, size) == 0);
    }
    else
    {
        CHECK(result.type == FVM_VALUE_NULL);
    }
    return true;
}


/* [GC:] EN: Interleave independent slots, overwrite host input, roll back a third
 * context and destroy the VM before disposing the remaining String holder.
 * RU: Чередовать независимые слоты, изменить буфер хоста, откатить третий
 * контекст и уничтожить VM до завершения контекста со строкой. */
bool scenario(FVM_Context *&owner)
{
    FVM_FREExtension *extension = 0;
    FVM_FREContext *a = 0;
    FVM_FREContext *b = 0;
    CHECK(outside() && fvm_gc_string_mode(owner, FVM_GC_STRINGS_TRACED) == FVM_OK);
    CHECK(fvm_fre_extension_open(owner, initialize, close_extension, &extension) == FVM_OK);
    next_slot = &first;
    CHECK(fvm_fre_context_create(extension, 0, &a) == FVM_OK && passed && outside());
    next_slot = &second;
    CHECK(fvm_fre_context_create(extension, 0, &b) == FVM_OK && passed && outside());
    CHECK(first.starts == 1 && second.starts == 1 && first.token != second.token);

    FVM_Value text, number, flag, null_value;
    CHECK(fvm_value_string_bytes(&text, seed, sizeof(seed) - 1) == FVM_OK);
    fvm_value_number(&number, 2.5);
    CHECK(invoke(owner, a, false, text) && invoke(owner, b, false, number));
    fvm_value_boolean(&flag, 0);
    CHECK(invoke(owner, a, true, flag) && invoke(owner, a, false, flag));
    fvm_value_number(&number, -4.25);
    CHECK(invoke(owner, b, true, number) && invoke(owner, a, false, flag));
    fvm_value_boolean(&flag, 1);
    CHECK(invoke(owner, a, true, flag) && invoke(owner, a, false, flag));
    fvm_value_undefined(&null_value);
    null_value.type = FVM_VALUE_NULL;
    CHECK(invoke(owner, a, true, null_value) && invoke(owner, a, false, null_value));
    CHECK(invoke(owner, b, false, number));

    char input[sizeof(payload)];
    std::memcpy(input, payload, sizeof(payload));
    CHECK(fvm_value_string_bytes(&text, input, sizeof(input) - 1) == FVM_OK);
    CHECK(invoke(owner, a, true, text));
    std::memset(input, 'x', sizeof(input));
    CHECK(fvm_value_string_bytes(&text, payload, sizeof(payload) - 1) == FVM_OK);
    CHECK(invoke(owner, a, false, text));
    next_slot = &rejected;
    FVM_FREContext *out = a;
    CHECK(fvm_fre_context_create(extension, 0, &out) == FVM_UNSUPPORTED && out == a);
    CHECK(passed && outside() && rejected.starts == 1 && rejected.ends == 1);
    CHECK(invoke(owner, b, false, number) && invoke(owner, a, false, text));
    CHECK(fvm_fre_context_dispose(b) == FVM_OK && passed && second.ends == 1);
    CHECK(invoke(owner, a, false, text));
    CHECK(fvm_gc_collect(owner, 0) == FVM_OK);
    fvm_context_destroy(owner);
    owner = 0;
    CHECK(outside() && first.ends == 0);
    CHECK(fvm_fre_context_dispose(a) == FVM_OK && passed && first.ends == 1);
    CHECK(fvm_fre_extension_close(extension) == FVM_OK && passed && outside());
    return true;
}
}


/* [GC:] EN: Keep the runtime alive across owner shutdown and detached cleanup.
 * RU: Сохранить среду до конца удаления владельца и отсоединённого контекста. */
int main()
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    FVM_Context *owner = 0;
    if (fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return 1;
    }
    const bool success = fvm_context_create(runtime, &owner) == FVM_OK && scenario(owner);
    if (owner)
    {
        fvm_context_destroy(owner);
    }
    fvm_runtime_destroy(runtime);
    if (!success || !passed)
    {
        return 1;
    }
    std::puts("PASS FRE ActionScript slots, fresh handles, traced GC, rollback and detached cleanup");
    return 0;
}
