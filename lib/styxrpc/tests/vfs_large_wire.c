/* Copyright (c) 2026 bhgv
 * EN: Transfer large positional VFS requests through the native 9P server.
 * RU: Передать большие позиционные запросы VFS через нативный сервер 9P.
 */
#define _FILE_OFFSET_BITS 64
#include <lib9.h>
#include <styx.h>
#include <styxserver.h>
#include "client.h"
#include "drivers/posix/fd.h"
#include "server.h"
#include "styxrpc/vfs_client.h"
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <unistd.h>

#define NODE 1U
#define FRAME_SIZE 16384U
#define BLOCK_SIZE (1024U * 1024U + 17U)
#define BASE_OFFSET (UINT64_C(48) << 30)

typedef struct Fixture
{
    Styxserver server;
    int file;
    unsigned reads;
    unsigned writes;
} Fixture;

static __thread Fixture *owner;


/* EN: Serve high offsets against a real sparse file and enforce the wire unit.
 * RU: Обслужить большие смещения разреженного файла с проверкой размера порции. */
static char *read_data(Qid qid, char *bytes, ulong *count, vlong offset)
{
    if (qid.path != NODE || *count > FRAME_SIZE - IOHDRSZ || offset < (vlong)BASE_OFFSET)
    {
        return Ebadarg;
    }
    ++owner->reads;
    ssize_t actual = pread(owner->file, bytes, *count, (off_t)offset);
    if (actual < 0)
    {
        return Ebadarg;
    }
    *count = (ulong)actual;
    return nil;
}


/* EN: Store acknowledged payloads at the exact offsets from the wire.
 * RU: Сохранить подтверждённые данные по точным смещениям из запроса. */
static char *write_data(Qid qid, char *bytes, ulong *count, vlong offset)
{
    if (qid.path != NODE || *count > FRAME_SIZE - IOHDRSZ || offset < (vlong)BASE_OFFSET)
    {
        return Ebadarg;
    }
    ++owner->writes;
    ssize_t actual = pwrite(owner->file, bytes, *count, (off_t)offset);
    if (actual < 0)
    {
        return Ebadarg;
    }
    *count = (ulong)actual;
    return nil;
}


/* EN: Own the native server until the client disconnects.
 * RU: Владеть нативным сервером до отключения клиента. */
static void *serve(void *state)
{
    owner = state;
    while (!styxwait(&owner->server) && !styxprocess(&owner->server))
    {
    }
    styxend(&owner->server);
    return NULL;
}


/* EN: Check both public positional APIs, EOF and overflow admission.
 * RU: Проверить оба публичных позиционных API, конец файла и переполнение. */
static int exchange(StyxClient *client, unsigned char *input, unsigned char *output)
{
    for (size_t i = 0; i < BLOCK_SIZE; ++i)
    {
        input[i] = (unsigned char)(i ^ (i >> 7) ^ (i >> 16));
    }
    size_t used = 1;
    int good = client && styxrpc_vfs_write_at(client, "data", BASE_OFFSET,
        input, BLOCK_SIZE, &used) == STYXRPC_IO_OK && used == BLOCK_SIZE &&
        styxrpc_vfs_read_at(client, "data", BASE_OFFSET,
            output, BLOCK_SIZE, &used) == STYXRPC_IO_OK && used == BLOCK_SIZE &&
        !memcmp(input, output, BLOCK_SIZE);
    StyxRpcVfsFile *file = NULL;
    good = good && styxrpc_vfs_open(client, "data", STYXRPC_FILE_RDWR, &file) == STYXRPC_IO_OK;
    uint64_t offset = BASE_OFFSET + BLOCK_SIZE;
    input[0] ^= 0xffU;
    output[BLOCK_SIZE] = 0xe7U;
    good = good && styxrpc_vfs_file_write(file, offset, input, BLOCK_SIZE, &used) == STYXRPC_IO_OK &&
        used == BLOCK_SIZE && styxrpc_vfs_file_read(file, offset, output, BLOCK_SIZE + 1U, &used) ==
        STYXRPC_IO_OK && used == BLOCK_SIZE && !memcmp(input, output, BLOCK_SIZE) &&
        output[BLOCK_SIZE] == 0xe7U &&
        styxrpc_vfs_file_write(file, STYXRPC_VFS_OFFSET_MAX, input, 2, &used) ==
        STYXRPC_IO_NOT_OPEN && used == 0;
    styxrpc_vfs_close(file, 0);
    return good;
}


/* EN: Connect the real provider and client, then check the sparse backing file.
 * RU: Соединить нативного провайдера с клиентом и проверить разреженный файл. */
static int run(Fixture *fixture, unsigned char *input, unsigned char *output)
{
    int fd[2];
    if (socketpair(AF_UNIX, SOCK_STREAM, 0, fd))
    {
        return 0;
    }
    Styxops ops = {.read = read_data, .write = write_data};
    RemotePhy *transport = phyposixfd(fd[1], PHY_STREAM | PHY_ORDERED | PHY_RELIABLE);
    if (!transport || styxphyinit(&fixture->server, &ops, transport, 0777, 1, 2))
    {
        close(fd[0]);
        return 0;
    }
    pthread_t thread;
    if (!styxaddfile(&fixture->server, Qroot, NODE, "data", 0666, "fixture") ||
        pthread_create(&thread, NULL, serve, fixture))
    {
        close(fd[0]);
        styxend(&fixture->server);
        return 0;
    }
    StyxClient *client = styxclientmountfd(fd[0], FRAME_SIZE, "fixture", "", 2500, 8);
    int good = exchange(client, input, output);
    styxclientshutdown(client);
    styxclientfree(client);
    pthread_join(thread, NULL);
    struct stat info;
    return good && !fstat(fixture->file, &info) &&
        (uint64_t)info.st_size == BASE_OFFSET + 2U * BLOCK_SIZE &&
        fixture->reads > 2 && fixture->writes > 2;
}


int main(void)
{
    unsigned char *input = malloc(BLOCK_SIZE);
    unsigned char *output = malloc(BLOCK_SIZE + 1U);
    char sparse[] = "vfs-large-XXXXXX";
    Fixture fixture = {.file = mkstemp(sparse)};
    int good = 0;
    if (fixture.file >= 0)
    {
        unlink(sparse);
        good = input && output && run(&fixture, input, output);
        close(fixture.file);
    }
    free(input);
    free(output);
    printf("%s large VFS transfer at 48 GiB, reads %u, writes %u\n",
        good ? "PASS" : "FAIL", fixture.reads, fixture.writes);
    return good ? 0 : 1;
}
