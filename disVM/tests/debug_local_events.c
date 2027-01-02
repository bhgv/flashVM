/* Copyright (c) 2027 bhgv
 * EN: Exercise scoped in-process debugger waits on the real native event and
 * cancellation implementation, independent of the managed VM.
 * RU: Проверить ожидание локального отладчика на реальных нативных событиях
 * и отмене, независимо от управляемой VM.
 */
#define _POSIX_C_SOURCE 200809L
#include "debugger/debugger.h"
#include "vfs/cancel.h"
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#define CHECK(condition) do { \
    if (!(condition)) { \
        fprintf(stderr, "local debugger event line %d: %s\n", __LINE__, #condition); \
        exit(EXIT_FAILURE); \
    } \
} while (0)

static const char first[] = "0123456789abcdef0123456789abcdef"; /* First private scope. */
static const char second[] = "fedcba9876543210fedcba9876543210"; /* Independent scope. */


/* EN: Keep an independent reader's cancellation token, cursor and result.
 * RU: Хранить независимые токен отмены, курсор и результат читателя. */
typedef struct Reader
{
    const char *key;          /* Borrowed immutable test capability. */
    int64_t cursor;            /* Last observed revision. */
    DVM_Cancel *cancel;        /* Owned by the test until joining. */
    int64_t result;            /* Read only after joining. */
    pthread_t thread;          /* Native blocking reader. */
} Reader;


/* EN: Wait indefinitely on the exact revision in reader; return no guest data.
 * RU: Бессрочно ждать конкретную ревизию reader; не возвращать гостевые данные. */
static void *read_event(void *opaque)
{
    Reader *reader = opaque;
    reader->result = dvm_debug_local_events_recv(reader->key, reader->cursor, -1, reader->cancel);
    return NULL;
}


/* EN: Start a reader with its own cancellation source. The notice can race
 * native subscribe, and the cursor must prevent that change from being lost.
 * RU: Запустить читателя с отдельной отменой. Событие может обогнать подписку,
 * но курсор не должен потерять изменение. */
static void start(Reader *reader, const char *key, int64_t cursor)
{
    reader->key = key;
    reader->cursor = cursor;
    reader->result = INT64_MIN;
    reader->cancel = dvm_cancel_create();
    CHECK(reader->cancel && !pthread_create(&reader->thread, NULL, read_event, reader));
}


/* EN: Join reader before inspecting its output, then release the test's token.
 * RU: Дождаться reader до чтения результата и снять токен теста. */
static int64_t finish(Reader *reader)
{
    CHECK(!pthread_join(reader->thread, NULL));
    dvm_cancel_release(reader->cancel);
    return reader->result;
}


/* EN: Test the immediate path, independent scopes, coalescing, concurrent
 * readers, cancellation/closure races and supervisor shutdown.
 * RU: Проверить готовые события, независимые области, объединение изменений,
 * параллельных читателей, гонки отмены/закрытия и остановку супервизора. */
int main(void)
{
    DVM_Cancel *cancel = dvm_cancel_create();
    CHECK(cancel && !dvm_debug_local_events_open(NULL));
    CHECK(!dvm_debug_local_events_open("a") && !dvm_debug_local_events_open("not-a-private-key"));
    CHECK(dvm_debug_local_events_open(first) && dvm_debug_local_events_open(second));
    CHECK(!dvm_debug_local_events_open(first));
    CHECK(dvm_debug_local_events_recv(first, 0, 0, cancel) == 1);
    CHECK(dvm_debug_local_events_recv(second, 0, 0, cancel) == 1);
    CHECK(dvm_debug_local_events_recv(first, 1, 0, cancel) == -1);
    CHECK(dvm_debug_local_events_recv(first, 1, 20, cancel) == -1);
    CHECK(!dvm_debug_local_events_recv(first, 2, 0, cancel));
    CHECK(!dvm_debug_local_events_recv(NULL, 0, 0, cancel));
    CHECK(!dvm_debug_local_events_recv(first, 0, 0, NULL));
    dvm_debug_local_events_notice(NULL);
    dvm_debug_local_events_close("z");
    CHECK(!dvm_debug_local_events_available("a"));

    /* Two readers must both see changes, without consuming the other's revision. */
    Reader a, b;
    int64_t revision = 1;
    for (unsigned iteration = 0; iteration < 128; ++iteration)
    {
        start(&a, first, revision);
        start(&b, first, revision);
        dvm_debug_local_events_notice(first);
        ++revision;
        CHECK(finish(&a) == revision && finish(&b) == revision);
        CHECK(dvm_debug_local_events_recv(second, 1, 0, cancel) == -1);
    }
    dvm_debug_local_events_notice(first);
    dvm_debug_local_events_notice(first);
    revision += 2;
    CHECK(dvm_debug_local_events_recv(first, revision - 2, 0, cancel) == revision);

    /* Allow the waiter to enter the condition, then interrupt it through its
     * actual cancellation callback rather than a timed status poll. */
    start(&a, first, revision);
    start(&b, first, revision);
    const struct timespec delay = {0, 20000000L};
    nanosleep(&delay, NULL);
    dvm_cancel_request(a.cancel);
    CHECK(!finish(&a));
    dvm_debug_local_events_notice(first);
    CHECK(finish(&b) == ++revision);
    dvm_cancel_request(cancel);
    CHECK(!dvm_debug_local_events_recv(first, 0, 0, cancel));
    dvm_cancel_release(cancel);

    /* Close the old scope with waiters, and keep another live scope isolated. */
    start(&a, first, revision);
    start(&b, second, 1);
    nanosleep(&delay, NULL);
    dvm_debug_local_events_close(first);
    CHECK(!finish(&a) && !dvm_debug_local_events_available(first));
    dvm_debug_local_events_notice(first);
    CHECK(dvm_debug_local_events_available(second));
    dvm_debug_local_events_shutdown();
    CHECK(!finish(&b) && !dvm_debug_local_events_available(second));
    CHECK(!dvm_debug_local_events_open(first));
    puts("PASS local debugger revisions, independent readers, cancellation and close");
    return EXIT_SUCCESS;
}
