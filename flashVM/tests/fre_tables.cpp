/* Copyright (c) 2026 bhgv
 * [GC:] EN: Exercise FRE export limits, atomic publication and exceptional cleanup
 * through the public host interface on one owner thread.
 * RU: Проверить через открытый API хоста в потоке владельца пределы таблицы FRE,
 * её атомарную публикацию и очистку при исключениях.
 */
#include "flashvm/fre.h"
#include <cstdio>
#include <cstring>
#include <new>

/* EN: Report the failed contract even in release builds.
 * RU: Сообщить о нарушении контракта и в релизной сборке. */
#define CHECK(test) do { if (!(test)) { std::fprintf(stderr, "FRE tables %d: %s\n", __LINE__, #test); return false; } } while (0)


/* EN: Configure the next initializer and observe each native cleanup.
 * RU: Настроить следующий инициализатор и отследить каждый вызов очистки. */
struct Probe
{
    const FRENamedFunction *entries; /* Current exports / Текущие записи. */
    uint32_t count;                  /* Announced size / Заявленное число. */
    const char *expected_type;       /* Expected nullable type / Ожидаемый тип или NULL. */
    unsigned int opened;             /* Extension attempts / Попытки открытия. */
    unsigned int closed;             /* Extension finalizers / Финализаторы расширения. */
    unsigned int started;            /* Context attempts / Попытки создания. */
    unsigned int finished;           /* Context finalizers / Финализаторы контекста. */
    bool mismatch;                   /* Unexpected data or type / Неверные данные или тип. */
    bool omit_init;                  /* Missing required hook / Нет обязательной функции. */
    bool fail_open;                  /* Throw during open / Исключение при открытии. */
    bool fail_close;                 /* Throw during close / Исключение при закрытии. */
    bool fail_start;                 /* Throw after data setup / Исключение после записи данных. */
    bool fail_memory;                /* Simulate bad_alloc / Имитировать bad_alloc. */
    bool fail_finish;                /* Throw during dispose / Исключение при удалении. */
};

static Probe probe; /* Single-threaded fixture / Данные однопоточного теста. */


/* EN: Return AS null for every test export. RU: Вернуть AS null для любой записи. */
static FREObject empty_call(FREContext, void *, uint32_t, FREObject [])
{
    return 0;
}


/* EN: Record the borrowed type and attach state before any possible failure.
 * RU: Проверить переданный тип и задать состояние до возможного сбоя. */
static void start_context(void *data, const uint8_t *type, FREContext context,
    uint32_t *count, const FRENamedFunction **table)
{
    ++probe.started;
    void *previous = data;
    if (data != &probe || (type == 0) != (probe.expected_type == 0) ||
        (type && std::strcmp(reinterpret_cast<const char *>(type), probe.expected_type) != 0) ||
        FREGetContextNativeData(context, &previous) != FRE_OK || previous ||
        FRESetContextNativeData(context, &probe) != FRE_OK)
    {
        probe.mismatch = true;
    }
    *count = probe.count;
    *table = probe.entries;
    if (probe.fail_start)
    {
        throw 1;
    }
    if (probe.fail_memory)
    {
        throw std::bad_alloc();
    }
}


/* EN: Check native data even on rollback after an initializer exception.
 * RU: Проверить данные даже при откате после исключения инициализатора. */
static void finish_context(FREContext context)
{
    ++probe.finished;
    void *data = 0;
    if (FREGetContextNativeData(context, &data) != FRE_OK || data != &probe)
    {
        probe.mismatch = true;
    }
    if (probe.fail_finish)
    {
        throw 1;
    }
}


/* EN: Supply callbacks or simulate a broken extension initializer.
 * RU: Передать обработчики или имитировать отказ инициализатора расширения. */
static void initialize(void **data, FREContextInitializer *init, FREContextFinalizer *finish)
{
    ++probe.opened;
    *data = &probe;
    *init = probe.omit_init ? 0 : start_context;
    *finish = finish_context;
    if (probe.fail_open)
    {
        throw 1;
    }
}


/* EN: Count every extension cleanup including failed opens.
 * RU: Учесть каждую очистку расширения, включая неудачное открытие. */
static void close_extension(void *data)
{
    ++probe.closed;
    if (data != &probe)
    {
        probe.mismatch = true;
    }
    if (probe.fail_close)
    {
        throw 1;
    }
}


/* EN: A rejected table needs one rollback and must preserve a live output slot.
 * RU: Отказ требует одного отката и сохранения действующего выходного значения. */
static bool rejected(FVM_FREExtension *extension, FVM_FREContext *live, FVM_Result expected)
{
    const unsigned int starts = probe.started;
    const unsigned int finishes = probe.finished;
    FVM_FREContext *out = live;
    CHECK(fvm_fre_context_create(extension, 0, &out) == expected && out == live);
    CHECK(probe.started == starts + 1 && probe.finished == finishes + 1 && !probe.mismatch);
    return true;
}


/* EN: Reject malformed records at the end of an otherwise valid table.
 * RU: Отклонить неверные записи в конце корректной части таблицы. */
static bool invalid_entries(FVM_FREExtension *extension, FVM_FREContext *live)
{
    FRENamedFunction entries[2];
    char duplicate[] = "f";
    entries[0].name = reinterpret_cast<const uint8_t *>("f");
    entries[0].functionData = 0;
    entries[0].function = empty_call;
    entries[1] = entries[0];
    probe.count = 2;
    probe.entries = 0;
    CHECK(rejected(extension, live, FVM_UNSUPPORTED));
    probe.entries = entries;
    entries[1].name = reinterpret_cast<const uint8_t *>(duplicate);
    CHECK(rejected(extension, live, FVM_UNSUPPORTED));
    entries[1].name = 0;
    CHECK(rejected(extension, live, FVM_UNSUPPORTED));
    entries[1].name = reinterpret_cast<const uint8_t *>("");
    CHECK(rejected(extension, live, FVM_UNSUPPORTED));
    entries[1].name = reinterpret_cast<const uint8_t *>("\xc3");
    CHECK(rejected(extension, live, FVM_UNSUPPORTED));
    entries[1].name = reinterpret_cast<const uint8_t *>("g");
    entries[1].function = 0;
    CHECK(rejected(extension, live, FVM_UNSUPPORTED));
    probe.fail_finish = true;
    CHECK(rejected(extension, live, FVM_ERROR));
    probe.fail_finish = false;
    probe.entries = 0;
    probe.count = 0;
    return true;
}


/* [GC:] EN: Admit exactly 4096 distinct names and retain the first and last
 * independently of later edits to the host's buffers.
 * RU: Принять ровно 4096 разных имён и сохранить первое и последнее
 * независимо от дальнейших правок буферов хоста. */
static bool table_limits(FVM_FREExtension *extension, FVM_FREContext *live)
{
    static FRENamedFunction entries[FVM_FRE_FUNCTION_LIMIT + 1]; /* Exports / Записи. */
    static char names[FVM_FRE_FUNCTION_LIMIT + 1][sizeof("f4294967295")]; /* Storage / Буферы. */
    CHECK(FVM_FRE_FUNCTION_LIMIT == 4096U);
    for (unsigned int i = 0; i <= FVM_FRE_FUNCTION_LIMIT; ++i)
    {
        std::sprintf(names[i], "f%u", i);
        entries[i].name = reinterpret_cast<const uint8_t *>(names[i]);
        entries[i].functionData = 0;
        entries[i].function = empty_call;
    }
    probe.entries = entries;
    probe.count = FVM_FRE_FUNCTION_LIMIT + 1;
    CHECK(rejected(extension, live, FVM_UNSUPPORTED));
    probe.count = FVM_FRE_FUNCTION_LIMIT;
    FVM_FREContext *context = 0;
    CHECK(fvm_fre_context_create(extension, 0, &context) == FVM_OK && context);
    names[0][0] = 'x';
    names[FVM_FRE_FUNCTION_LIMIT - 1][0] = 'y';
    FVM_Object *first = 0;
    FVM_Object *last = 0;
    CHECK(fvm_fre_context_function(context, "f0", 2, &first) == FVM_OK && first);
    CHECK(fvm_fre_context_function(context, "f4095", 5, &last) == FVM_OK && last && first != last);
    FVM_Object *again = last;
    CHECK(fvm_fre_context_function(context, "x0", 2, &again) == FVM_NOT_FOUND && again == last);
    CHECK(fvm_fre_context_function(context, "f0", 2, &again) == FVM_OK && again == first);
    CHECK(fvm_fre_context_dispose(context) == FVM_OK);
    probe.entries = 0;
    probe.count = 0;
    return true;
}


/* [GC:] EN: Count bytes with a two-byte UTF-8 suffix. Invalid types fail
 * before the context initializer, invalid table names require rollback.
 * RU: Проверить байтовый предел с двухбайтовой буквой UTF-8. Неверный тип
 * отбрасывается до инициализатора, неверное имя в таблице требует отката. */
static bool text_limits(FVM_FREExtension *extension, FVM_FREContext *live)
{
    CHECK(FVM_FRE_NAME_LIMIT == 1024U);
    const size_t limit = FVM_FRE_NAME_LIMIT;
    char name[FVM_FRE_NAME_LIMIT + 2];
    std::memset(name, 'a', limit - 2);
    std::memcpy(name + limit - 2, "\xc3\xa9", 3);
    FRENamedFunction entry;
    entry.name = reinterpret_cast<const uint8_t *>(name);
    entry.functionData = 0;
    entry.function = empty_call;
    probe.entries = &entry;
    probe.count = 1;
    probe.expected_type = name;
    FVM_FREContext *context = 0;
    CHECK(fvm_fre_context_create(extension, name, &context) == FVM_OK && context && !probe.mismatch);
    probe.expected_type = 0;
    FVM_Object *function = 0;
    CHECK(fvm_fre_context_function(context, name, limit, &function) == FVM_OK && function);

    name[limit] = 'x';
    name[limit + 1] = 0;
    FVM_Object *out = function;
    CHECK(fvm_fre_context_function(context, name, limit + 1, &out) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_fre_context_function(context, name, limit - 1, &out) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_fre_context_function(context, "a\0b", 3, &out) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_fre_context_function(context, "", 0, &out) == FVM_INVALID_ARGUMENT && out == function);
    out = 0;
    CHECK(fvm_fre_context_function(context, name, limit, &out) == FVM_OK && out == function);
    const unsigned int starts = probe.started;
    const unsigned int finishes = probe.finished;
    FVM_FREContext *target = live;
    CHECK(fvm_fre_context_create(extension, name, &target) == FVM_INVALID_ARGUMENT && target == live);
    CHECK(fvm_fre_context_create(extension, "\xc3", &target) == FVM_INVALID_ARGUMENT && target == live);
    CHECK(probe.started == starts && probe.finished == finishes);
    CHECK(rejected(extension, live, FVM_UNSUPPORTED));
    CHECK(fvm_fre_context_dispose(context) == FVM_OK);
    probe.entries = 0;
    probe.count = 0;
    return true;
}


/* EN: Fail after assigning callbacks and native data. A throwing finalizer
 * consumes its handle and must not prevent a subsequent clean lifecycle.
 * RU: Проверить отказ после записи обработчиков и данных. Исключение
 * финализатора уничтожает дескриптор и не мешает новому циклу работы. */
static bool failures(FVM_Context *owner, FVM_FREExtension *extension, FVM_FREContext *live)
{
    FVM_FREExtension *out = extension;
    CHECK(fvm_fre_extension_open(owner, 0, close_extension, &out) == FVM_INVALID_ARGUMENT);
    CHECK(out == extension && probe.opened == 1 && probe.closed == 0);
    probe.omit_init = true;
    CHECK(fvm_fre_extension_open(owner, initialize, close_extension, &out) == FVM_UNSUPPORTED);
    CHECK(out == extension && probe.opened == 2 && probe.closed == 1);
    probe.fail_close = true;
    CHECK(fvm_fre_extension_open(owner, initialize, close_extension, &out) == FVM_ERROR);
    CHECK(out == extension && probe.opened == 3 && probe.closed == 2);
    probe.omit_init = false;
    probe.fail_close = false;
    probe.fail_open = true;
    CHECK(fvm_fre_extension_open(owner, initialize, close_extension, &out) == FVM_ERROR);
    CHECK(out == extension && probe.opened == 4 && probe.closed == 3 && !probe.mismatch);
    probe.fail_open = false;

    probe.fail_start = true;
    CHECK(rejected(extension, live, FVM_ERROR));
    probe.fail_start = false;
    probe.fail_memory = true;
    CHECK(rejected(extension, live, FVM_OUT_OF_MEMORY));
    probe.fail_finish = true;
    CHECK(rejected(extension, live, FVM_ERROR));
    probe.fail_memory = false;
    CHECK(fvm_fre_extension_close(extension) == FVM_INVALID_ARGUMENT && probe.closed == 3);
    CHECK(fvm_fre_context_dispose(live) == FVM_ERROR && probe.started == probe.finished);
    probe.fail_finish = false;
    probe.fail_close = true;
    CHECK(fvm_fre_extension_close(extension) == FVM_ERROR && probe.closed == 4);
    probe.fail_close = false;
    CHECK(fvm_fre_extension_open(owner, initialize, close_extension, &out) == FVM_OK);
    probe.expected_type = "";
    FVM_FREContext *fresh = 0;
    CHECK(fvm_fre_context_create(out, "", &fresh) == FVM_OK && fresh);
    CHECK(fvm_fre_context_dispose(fresh) == FVM_OK);
    CHECK(fvm_fre_extension_close(out) == FVM_OK);
    CHECK(probe.opened == probe.closed && probe.started == probe.finished && !probe.mismatch);
    return true;
}


/* EN: Keep an empty context alive as a sentinel for unsuccessful output writes.
 * RU: Оставить пустой контекст для контроля выходных параметров при отказах. */
static bool run(FVM_Context *owner)
{
    FVM_FREExtension *extension = 0;
    FVM_FREContext *live = 0;
    CHECK(fvm_fre_extension_open(owner, initialize, close_extension, &extension) == FVM_OK);
    CHECK(fvm_fre_context_create(extension, 0, &live) == FVM_OK && live);
    FVM_Object *out = 0;
    CHECK(fvm_fre_context_function(live, "f", 1, &out) == FVM_NOT_FOUND && !out);
    CHECK(invalid_entries(extension, live));
    CHECK(table_limits(extension, live));
    CHECK(text_limits(extension, live));
    CHECK(fvm_fre_context_function(live, "f", 1, &out) == FVM_NOT_FOUND && !out);
    CHECK(failures(owner, extension, live));
    return true;
}


/* [GC:] EN: Verify no finalizer runs again during owner shutdown.
 * RU: Убедиться, что удаление владельца не повторяет финализацию. */
int main()
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    FVM_Context *owner = 0;
    if (fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return 1;
    }
    const bool ready = fvm_context_create(runtime, &owner) == FVM_OK;
    const bool passed = ready && run(owner);
    if (ready)
    {
        fvm_context_destroy(owner);
    }
    fvm_runtime_destroy(runtime);
    if (!passed || probe.closed != probe.opened || probe.finished != probe.started || probe.mismatch)
    {
        return 1;
    }
    std::puts("PASS FRE table and UTF-8 byte limits, atomic rollback, throwing initializers and finalizers");
    return 0;
}
