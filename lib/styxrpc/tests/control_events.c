/* Copyright (c) 2027 bhgv
 * EN: Verify deferred debugger stream lifetime and independent cursors.
 * RU: Проверить время жизни потока событий и независимые курсоры.
 */
#include "styxrpc/control.h"
#include "styxrpc/control_events.h"
#include "styxrpc/module_slot.h"
#include "client.h"
#include "drivers/posix/fd.h"
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>


#define CHECK(x) do { if (!(x)) { fprintf(stderr, "control events line %d: %s\n", __LINE__, #x); exit(1); } } while (0)


/* EN: Refuse unused owner commands and uploads; serve a minimal state.
 * RU: Отклонить неиспользуемые команды и загрузки; выдать краткое состояние. */
static int upload(void *context, const void *bytes, size_t size)
{
    (void)context;
    (void)bytes;
    (void)size;
    return 0;
}


/* EN: Accept no command in this fixture. / RU: Не принимать команды в тесте. */
static int command(void *context, StyxRpcControlCommand value)
{
    (void)context;
    (void)value;
    return 0;
}


/* EN: Copy a status byte to an independent fid. / RU: Выдать байт состояния отдельному fid. */
static int status(void *context, char *bytes, size_t capacity, size_t *used)
{
    (void)context;
    if (!capacity)
    {
        return 0;
    }
    bytes[0] = 's';
    *used = 1;
    return 1;
}


/* EN: Own the wire dispatcher until peer disconnect. / RU: Владеть диспетчером до обрыва. */
static void *dispatch(void *server)
{
    while (styxrpc_server_step(server))
    {
    }
    return NULL;
}


typedef struct Reader
{
    StyxFid *fid; /* Borrowed by this one reader until join. */
    StyxCancel *cancel; /* Explicit cancellation capability. */
    uint64_t offset; /* Delivered stream position before the wait. */
    StyxTransfer result; /* Confirmed transfer after join. */
    char byte; /* Returned event. */
    int done; /* Atomic completion flag for idle checks. */
} Reader;


/* EN: Block without an ordinary RPC deadline; only a publication or cancel finishes.
 * RU: Ждать без обычного срока RPC; завершение только по публикации или отмене. */
static void *read_event(void *state)
{
    Reader *reader = state;
    styxclientreadwatch(reader->fid, reader->offset, &reader->byte, 1, reader->cancel, &reader->result);
    __atomic_store_n(&reader->done, 1, __ATOMIC_RELEASE);
    return NULL;
}


/* EN: Open independent read fids and verify one initial event each.
 * RU: Открыть независимые fid чтения и проверить начальное событие каждого. */
static StyxFid *open_reader(StyxClient *client)
{
    StyxFid *fid = styxclientwalk(client, STYXRPC_CONTROL_EVENTS_NAME);
    CHECK(fid && styxclientopen(fid, 0));
    StyxTransfer result;
    char byte;
    styxclientread(fid, 0, &byte, 1, &result);
    CHECK(result.success && result.count == 1 && byte == 1);
    return fid;
}


/* EN: Run both standalone and mixed control trees over real connected streams.
 * RU: Проверить самостоятельное и смешанное дерево по соединённым потокам. */
static void exercise(int mixed)
{
    int sockets[2];
    CHECK(!socketpair(AF_UNIX, SOCK_STREAM, 0, sockets));
    StyxRpcControlSpec spec = {NULL, 64, upload, command, status};
    StyxRpcControl *control = NULL;
    CHECK(styxrpc_control_create(&spec, &control) == STYXRPC_OK);
    StyxRpcModuleSlot *slot = mixed ? styxrpc_module_slot_create(control) : NULL;
    CHECK(!mixed || slot);
    StyxRpcServer *server = styxrpc_server_create(
        phyposixfd(sockets[1], PHY_STREAM | PHY_ORDERED | PHY_RELIABLE),
        mixed ? &styxrpc_module_slot_tree : &styxrpc_control_tree, mixed ? (void *)slot : control);
    CHECK(server && styxrpc_control_enable_events(control, server));
    pthread_t owner, first, second;
    CHECK(!pthread_create(&owner, NULL, dispatch, server));
    StyxClient *client = styxclientmountfd(sockets[0], 4096, "test", "", 250, 8);
    CHECK(client && styxclientwatchable(client));
    Reader a = {0}, b = {0};
    a.fid = open_reader(client);
    b.fid = open_reader(client);
    a.cancel = styxcancelcreate();
    b.cancel = styxcancelcreate();
    a.offset = b.offset = 1;
    CHECK(a.cancel && b.cancel && !pthread_create(&first, NULL, read_event, &a) &&
        !pthread_create(&second, NULL, read_event, &b));
    usleep(450000); /* Exceed ordinary RPC deadline with no publication. */
    CHECK(!__atomic_load_n(&a.done, __ATOMIC_ACQUIRE) && !__atomic_load_n(&b.done, __ATOMIC_ACQUIRE));
    StyxFid *state = styxclientwalk(client, ".state");
    CHECK(state && styxclientopen(state, 0));
    StyxTransfer result;
    char byte;
    styxclientread(state, 0, &byte, 1, &result);
    CHECK(result.success && result.count == 1 && byte == 's');
    styxclientclunk(state);
    styxrpc_control_notice(control);
    pthread_join(first, NULL);
    pthread_join(second, NULL);
    CHECK(a.result.success && a.result.count == 1 && a.byte == 1 &&
        b.result.success && b.result.count == 1 && b.byte == 1);
    a.offset = 2;
    styxcancelfree(a.cancel);
    a.cancel = styxcancelcreate();
    CHECK(a.cancel);
    __atomic_store_n(&a.done, 0, __ATOMIC_RELEASE);
    CHECK(!pthread_create(&first, NULL, read_event, &a));
    usleep(100000);
    CHECK(!__atomic_load_n(&a.done, __ATOMIC_ACQUIRE));
    styxcancelrequest(a.cancel);
    pthread_join(first, NULL);
    CHECK(a.result.cancelled && !a.result.count);
    styxclientclunk(a.fid);
    styxcancelfree(a.cancel);
    /* Cancellation of a must not consume b's next publication. */
    styxrpc_control_notice(control);
    styxclientread(b.fid, 2, &byte, 1, &result);
    CHECK(result.success && result.count == 1 && byte == 1);
    styxclientclunk(b.fid);
    styxcancelfree(b.cancel);
    styxclientshutdown(client);
    styxclientfree(client);
    pthread_join(owner, NULL);
    styxrpc_server_destroy(server);
    styxrpc_module_slot_destroy(slot);
    styxrpc_control_destroy(control);
}


/* EN: Check both trees. / RU: Проверить оба дерева. */
int main(void)
{
    exercise(0);
    exercise(1);
    puts("PASS deferred control events: independent readers, control progress, cancellation");
    return 0;
}
