/* Copyright (c) 2026 bhgv
 * [GC:] EN: Exercise portable FRE status producers, owner-only FIFO polling
 * and token retirement during disposal, rollback and owner destruction.
 * RU: Проверить отправку сообщений FRE из разных потоков, чтение очереди
 * владельцем и отзыв токена при удалении, откате и завершении VM.
 */
#include "flashvm/fre.h"
#include "flashvm/function.h"
#include "../ports/thread_port.h"
#include <cstdio>
#include <cstring>

/* EN: Report errors in release builds. RU: Проверять и в релизных сборках. */
#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "FRE status %d: %s\n", __LINE__, #x); return false; } } while (0)

namespace
{
FREContext latest = 0;           /* Token captured at startup / Токен инициализатора. */
FVM_FREContext *calling = 0;     /* Host handle during invocation / Контекст хоста при вызове. */
bool passed = true;              /* Results on owner thread / Проверки в потоке владельца. */
bool reject_table = false;       /* Force context rollback / Вызвать откат создания. */
unsigned int starts = 0;         /* Initializer count / Число запусков. */
unsigned int ends = 0;           /* Finalizer count / Число завершений. */


/* EN: Submit terminated text using only the opaque token.
 * RU: Передать строки с нулём только по непрозрачному токену. */
FREResult post(FREContext token, const char *code, const char *level)
{
    return FREDispatchStatusEventAsync(token, reinterpret_cast<const uint8_t *>(code),
        reinterpret_cast<const uint8_t *>(level));
}


/* EN: Compare both fields, including the terminators, without scanning output.
 * RU: Сравнить оба поля вместе с завершающими нулями, не сканируя результат. */
bool matches(const FVM_FREStatus &event, const char *code, const char *level)
{
    return std::memcmp(event.code, code, std::strlen(code) + 1) == 0 &&
        std::memcmp(event.level, level, std::strlen(level) + 1) == 0;
}


/* EN: Expect one complete event. RU: Прочитать и проверить одно событие. */
bool receive(FVM_FREContext *context, const char *code, const char *level)
{
    FVM_FREStatus event;
    std::memset(&event, 'x', sizeof(event));
    CHECK(fvm_fre_context_poll_status(context, &event) == FVM_OK);
    CHECK(matches(event, code, level));
    return true;
}


/* EN: Check the entire output buffer on rejected or empty polls.
 * RU: При отказе или пустой очереди проверить весь выходной буфер. */
bool unchanged(FVM_FREContext *context, FVM_Result expected)
{
    FVM_FREStatus event;
    unsigned char before[sizeof(event)];
    std::memset(&event, 'x', sizeof(event));
    std::memcpy(before, &event, sizeof(event));
    CHECK(fvm_fre_context_poll_status(context, &event) == expected);
    CHECK(std::memcmp(before, &event, sizeof(event)) == 0);
    return true;
}


/* EN: Only the host polls. The callback can append behind the waiting event.
 * RU: Читает только хост. Обработчик может добавить событие в хвост. */
FREObject notify(FREContext token, void *, uint32_t, FREObject[])
{
    passed = passed && calling && unchanged(calling, FVM_INVALID_ARGUMENT) &&
        post(token, "callback", "info") == FRE_OK;
    return 0;
}


/* EN: Post before publishing the table. Optionally provoke rollback.
 * RU: Отправить событие до публикации таблицы. При необходимости вызвать откат. */
void start(void *, const uint8_t *, FREContext token, uint32_t *count, const FRENamedFunction **table)
{
    static const FRENamedFunction entry = {
        reinterpret_cast<const uint8_t *>("notify"), 0, notify
    };
    latest = token;
    ++starts;
    passed = passed && post(token, "created", "info") == FRE_OK;
    *count = 1;
    *table = reject_table ? 0 : &entry;
}


/* EN: Retirement precedes every finalizer, including failed publication.
 * RU: Токен отзывается до любого финализатора, включая откат публикации. */
void finish(FREContext token)
{
    ++ends;
    passed = passed && post(token, "final", "late") == FRE_INVALID_ARGUMENT;
}


/* EN: Install context callbacks. RU: Зарегистрировать обработчики контекста. */
void initialize(void **data, FREContextInitializer *init, FREContextFinalizer *end)
{
    *data = 0;
    *init = start;
    *end = finish;
}


/* EN: A foreign thread owns just a saved token and its private counters.
 * The owner reads the results only after joining the worker.
 * RU: У потока только сохранённый токен и собственные счётчики.
 * Владелец читает результат лишь после завершения потока. */
struct Producer
{
    FREContext token;    /* Never a VM pointer / Не указатель VM. */
    unsigned int sent;   /* Successful posts / Принятые события. */
    bool retired;        /* Late posts rejected / Поздние отправки отклонены. */
};


/* EN: Keep the queue busy until retirement. A full queue is backpressure,
 * not completion. Bound retries to avoid hanging on an implementation error.
 * RU: Отправлять до отзыва. При полной очереди ждать свободного места.
 * Ограничить повторы на случай ошибки реализации. */
void produce(void *argument)
{
    Producer *job = static_cast<Producer *>(argument);
    unsigned int waits = 0;
    unsigned int retries = 0;
    while (waits < 3000 && job->sent < 2 * FVM_FRE_STATUS_LIMIT)
    {
        char code[sizeof("n4294967295")];
        std::sprintf(code, "n%u", job->sent);
        const FREResult result = post(job->token, code, "worker");
        if (result == FRE_OK)
        {
            ++job->sent;
        }
        else if (result == FRE_INSUFFICIENT_MEMORY)
        {
            if (++retries == FVM_FRE_STATUS_LIMIT)
            {
                retries = 0;
                ++waits;
                fvm_port_thread_sleep_us(1000);
            }
        }
        else if (result == FRE_INVALID_ARGUMENT)
        {
            for (unsigned int i = 0; i < FVM_FRE_STATUS_LIMIT; ++i)
            {
                if (post(job->token, "again", "late") != FRE_INVALID_ARGUMENT)
                {
                    return;
                }
            }
            job->retired = true;
            return;
        }
        else
        {
            return;
        }
    }
}


/* [GC:] EN: Synchronize via the FIFO itself, then retire while the worker is
 * still posting. Join on every path before reading or releasing the job.
 * RU: Синхронизироваться через саму очередь, отозвать токен при работающем
 * отправителе. Всегда ждать завершения до чтения или удаления задания. */
bool retire(FVM_Context *&owner, FVM_FREContext *context, FREContext token, bool detach)
{
    Producer job = {token, 0, false};
    FVM_PortThread *thread = fvm_port_thread_start(produce, &job);
    CHECK(thread);
    const unsigned int target = FVM_FRE_STATUS_LIMIT / 2;
    unsigned int read = 0;
    unsigned int waits = 0;
    while (read < target && waits < 3000)
    {
        FVM_FREStatus event;
        const FVM_Result status = fvm_fre_context_poll_status(context, &event);
        if (status == FVM_NOT_FOUND)
        {
            ++waits;
            fvm_port_thread_sleep_us(1000);
            continue;
        }
        char code[sizeof("n4294967295")];
        std::sprintf(code, "n%u", read);
        if (status != FVM_OK || !matches(event, code, "worker"))
        {
            break;
        }
        ++read;
    }

    FVM_Result result = FVM_OK;
    if (detach)
    {
        fvm_context_destroy(owner);
        owner = 0;
    }
    else
    {
        result = fvm_fre_context_dispose(context);
    }
    fvm_port_thread_join(thread);
    CHECK(result == FVM_OK && read == target && job.sent >= target && job.retired && passed);
    CHECK(post(token, "again", "owner") == FRE_INVALID_ARGUMENT);
    if (detach)
    {
        CHECK(unchanged(context, FVM_INVALID_ARGUMENT));
        CHECK(fvm_fre_context_dispose(context) == FVM_OK && passed);
    }
    return true;
}


/* EN: Validate each field separately, including UTF-8 byte lengths. The queued
 * event must not refer back to either mutable input buffer.
 * RU: Проверить каждое поле, в том числе длину UTF-8 в байтах. Событие
 * в очереди не должно зависеть от изменяемых входных буферов. */
bool fields(FVM_FREContext *context, FREContext token)
{
    CHECK(FVM_FRE_STATUS_TEXT_LIMIT == 4096U);
    CHECK(unchanged(0, FVM_INVALID_ARGUMENT));
    CHECK(post(0, "x", "y") == FRE_INVALID_ARGUMENT);
    CHECK(post(&context, "x", "y") == FRE_INVALID_ARGUMENT);
    CHECK(post(token, 0, "y") == FRE_INVALID_ARGUMENT);
    CHECK(post(token, "x", 0) == FRE_INVALID_ARGUMENT);
    CHECK(post(token, "\xc0\x80", "y") == FRE_INVALID_ARGUMENT);
    CHECK(post(token, "x", "\xed\xa0\x80") == FRE_INVALID_ARGUMENT);
    CHECK(post(token, "\xc3", "y") == FRE_INVALID_ARGUMENT);

    const size_t limit = FVM_FRE_STATUS_TEXT_LIMIT;
    char text[FVM_FRE_STATUS_TEXT_LIMIT + 2];
    std::memset(text, 'b', limit - 2);
    std::memcpy(text + limit - 2, "\xc3\xa9x", 4);
    CHECK(post(token, text, "y") == FRE_INVALID_ARGUMENT);
    CHECK(post(token, "x", text) == FRE_INVALID_ARGUMENT);
    CHECK(unchanged(context, FVM_NOT_FOUND));
    text[limit] = 0;
    CHECK(post(token, text, text) == FRE_OK);
    CHECK(fvm_fre_context_poll_status(context, 0) == FVM_INVALID_ARGUMENT);
    CHECK(receive(context, text, text));

    char code[] = "ok\0hidden";
    char level[] = "\xd0\x91";
    CHECK(post(token, code, level) == FRE_OK);
    code[0] = 'x';
    level[0] = 'y';
    CHECK(receive(context, "ok", "\xd0\x91"));
    CHECK(post(token, "", "") == FRE_OK && receive(context, "", ""));
    CHECK(unchanged(context, FVM_NOT_FOUND));
    return true;
}


/* EN: Fill one queue, interleave traffic on the other and reuse freed space.
 * Inspect every event across wraparound and verify the overflow was dropped.
 * RU: Заполнить одну очередь, проверить независимость другой, заново занять
 * свободные места и проверить порядок и отсутствие лишнего события. */
bool queues(FVM_FREContext *a, FREContext first, FVM_FREContext *b, FREContext second)
{
    CHECK(FVM_FRE_STATUS_LIMIT == 64U);
    const unsigned int half = FVM_FRE_STATUS_LIMIT / 2;
    char code[sizeof("n4294967295")];
    for (unsigned int i = 0; i < FVM_FRE_STATUS_LIMIT; ++i)
    {
        std::sprintf(code, "n%u", i);
        CHECK(post(first, code, "A") == FRE_OK);
    }
    CHECK(post(first, "discard", "A") == FRE_INSUFFICIENT_MEMORY);
    CHECK(post(second, "one", "B") == FRE_OK);
    CHECK(post(second, "two", "B") == FRE_OK);
    for (unsigned int i = 0; i < half; ++i)
    {
        std::sprintf(code, "n%u", i);
        CHECK(receive(a, code, "A"));
        std::sprintf(code, "n%u", i + FVM_FRE_STATUS_LIMIT);
        CHECK(post(first, code, "A") == FRE_OK);
    }
    CHECK(post(first, "discard again", "A") == FRE_INSUFFICIENT_MEMORY);
    CHECK(receive(b, "one", "B") && receive(b, "two", "B"));
    CHECK(unchanged(b, FVM_NOT_FOUND));
    for (unsigned int i = half; i < FVM_FRE_STATUS_LIMIT + half; ++i)
    {
        std::sprintf(code, "n%u", i);
        CHECK(receive(a, code, "A"));
    }
    CHECK(unchanged(a, FVM_NOT_FOUND));
    return true;
}


/* EN: Wake accounting is serialized by the FRE status registry. The test
 * reads the count only when the producer has joined or is absent.
 * RU: Счётчик сигналов защищён реестром FRE. Читаем его только
 * после join или при отсутствии отправителя. */
struct WakeProbe
{
    unsigned int signals;  /* Native wakes / Нативные сигналы. */
    FREContext token;      /* Worker post destination / Токен отправителя. */
    FREResult result;      /* Written before join / Записано до join. */
};


/* EN: Record a native signal, without VM entry or locking.
 * RU: Записать нативный сигнал без входа в VM или блокировок. */
void wake_status(void *state)
{
    ++static_cast<WakeProbe *>(state)->signals;
}


/* EN: Submit exactly one event from a foreign thread.
 * RU: Отправить одно событие из другого потока. */
void wake_producer(void *state)
{
    WakeProbe *probe = static_cast<WakeProbe *>(state);
    probe->result = post(probe->token, "wake", "worker");
}


/* EN: Verify a count without consuming any record.
 * RU: Проверить число событий без извлечения записи. */
bool pending(FVM_FREExtension *extension, size_t expected)
{
    size_t count = 0;
    CHECK(fvm_fre_extension_status_pending(extension, &count) == FVM_OK && count == expected);
    return true;
}


/* EN: Verify immediate notification, replacement, asynchronous posting,
 * clearing and aggregate counts across two independent instance FIFOs.
 * RU: Проверить немедленный сигнал, замену, отправку из другого потока,
 * снятие сигнала и общий счётчик двух независимых FIFO. */
bool notifications(FVM_FREExtension *extension, FVM_FREContext *a, FREContext first,
    FVM_FREContext *b, FREContext second)
{
    WakeProbe old = {0, first, FRE_INVALID_ARGUMENT};
    WakeProbe replacement = {0, second, FRE_INVALID_ARGUMENT};
    CHECK(pending(extension, 0));
    CHECK(post(first, "one", "A") == FRE_OK && post(second, "two", "B") == FRE_OK);
    CHECK(pending(extension, 2));
    CHECK(fvm_fre_extension_status_notify(extension, wake_status, &old) == FVM_OK && old.signals == 1);
    FVM_PortThread *thread = fvm_port_thread_start(wake_producer, &old);
    CHECK(thread);
    fvm_port_thread_join(thread);
    CHECK(old.result == FRE_OK && old.signals == 2 && pending(extension, 3));
    CHECK(fvm_fre_extension_status_notify(extension, wake_status, &replacement) == FVM_OK);
    CHECK(replacement.signals == 1 && old.signals == 2);
    CHECK(post(second, "three", "B") == FRE_OK && replacement.signals == 2);
    CHECK(post(second, "\xc0\x80", "invalid") == FRE_INVALID_ARGUMENT && replacement.signals == 2);
    CHECK(fvm_fre_extension_status_notify(extension, 0, &old) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_fre_extension_status_notify(extension, 0, 0) == FVM_OK);
    CHECK(post(first, "four", "A") == FRE_OK && replacement.signals == 2 && old.signals == 2);
    CHECK(pending(extension, 5));
    CHECK(receive(a, "one", "A") && receive(b, "two", "B") && pending(extension, 3));
    CHECK(receive(a, "wake", "worker") && receive(a, "four", "A"));
    CHECK(receive(b, "three", "B") && pending(extension, 0));
    CHECK(fvm_fre_extension_status_notify(extension, wake_status, &replacement) == FVM_OK);
    for (unsigned int i = 0; i < FVM_FRE_STATUS_LIMIT; ++i)
    {
        CHECK(post(first, "limit", "A") == FRE_OK);
    }
    const unsigned int full_signals = replacement.signals;
    CHECK(post(first, "discard", "A") == FRE_INSUFFICIENT_MEMORY);
    CHECK(replacement.signals == full_signals && pending(extension, FVM_FRE_STATUS_LIMIT));
    CHECK(fvm_fre_extension_status_notify(extension, 0, 0) == FVM_OK);
    for (unsigned int i = 0; i < FVM_FRE_STATUS_LIMIT; ++i)
    {
        CHECK(receive(a, "limit", "A"));
    }
    CHECK(pending(extension, 0));
    return true;
}


/* [GC:] EN: Exercise both endpoints of the token lifetime on the owner thread.
 * A failed context must not leave a queue behind or reuse an earlier token.
 * RU: Проверить границы жизни токена в потоке владельца. После отказа не
 * должно остаться очереди или возможности повторного использования токена. */
bool scenario(FVM_Context *&owner)
{
    FVM_FREExtension *extension = 0;
    FVM_FREContext *a = 0;
    FVM_FREContext *b = 0;
    CHECK(fvm_fre_extension_open(owner, initialize, 0, &extension) == FVM_OK);
    CHECK(fvm_fre_context_create(extension, 0, &a) == FVM_OK && passed);
    const FREContext first = latest;
    CHECK(fvm_fre_context_create(extension, 0, &b) == FVM_OK && passed);
    const FREContext second = latest;
    CHECK(first && second && first != second);
    FVM_Object *fn = 0;
    FVM_Value result;
    CHECK(fvm_fre_context_function(a, "notify", 6, &fn) == FVM_OK);
    calling = a;
    CHECK(fvm_function_invoke(owner, fn, 0, 0, 0, &result) == FVM_OK && passed);
    calling = 0;
    CHECK(receive(a, "created", "info") && receive(a, "callback", "info"));
    CHECK(receive(b, "created", "info"));
    CHECK(fields(a, first));
    CHECK(queues(a, first, b, second));
    CHECK(notifications(extension, a, first, b, second));
    WakeProbe detach_wake = {0, second, FRE_INVALID_ARGUMENT};
    CHECK(fvm_fre_extension_status_notify(extension, wake_status, &detach_wake) == FVM_OK);

    CHECK(retire(owner, a, first, false) && ends == 1);
    CHECK(pending(extension, 0) && detach_wake.signals >= FVM_FRE_STATUS_LIMIT / 2);
    CHECK(post(second, "still", "live") == FRE_OK);
    reject_table = true;
    FVM_FREContext *out = b;
    CHECK(fvm_fre_context_create(extension, 0, &out) == FVM_UNSUPPORTED && out == b);
    reject_table = false;
    CHECK(passed && ends == 2 && latest != first && latest != second);
    CHECK(pending(extension, 1));
    CHECK(post(latest, "rejected", "late") == FRE_INVALID_ARGUMENT);
    CHECK(post(first, "reused", "late") == FRE_INVALID_ARGUMENT);
    CHECK(receive(b, "still", "live") && unchanged(b, FVM_NOT_FOUND));
    CHECK(retire(owner, b, second, true) && starts == 3 && starts == ends);
    const unsigned int signals = detach_wake.signals;
    size_t unchanged_count = 19;
    CHECK(fvm_fre_extension_status_pending(extension, &unchanged_count) == FVM_INVALID_ARGUMENT && unchanged_count == 19);
    CHECK(fvm_fre_extension_status_notify(extension, wake_status, &detach_wake) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_fre_extension_close(extension) == FVM_OK);
    CHECK(detach_wake.signals == signals);
    CHECK(post(second, "closed", "late") == FRE_INVALID_ARGUMENT);
    return true;
}
}


/* [GC:] EN: Keep the runtime until all workers are joined and contexts closed.
 * RU: Удалить среду лишь после завершения всех потоков и закрытия контекстов. */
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
    std::puts("PASS FRE status FIFO, UTF-8 limits, asynchronous posting and token retirement");
    return 0;
}
