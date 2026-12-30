/* Copyright (c) 2026 bhgv
 * EN: Real Styx input publication, fragmentation, exclusive admission and codec refusal.
 * RU: Реальная публикация ввода Styx, дробление, исключительный допуск и отказ кодека.
 */
#define _POSIX_C_SOURCE 200809L
#include "input_fixture.h"
#include "styxrpc/vfs_client.h"
#include "client.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <unistd.h>

#define CHECK(test) do { if (!(test)) { fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #test); exit(1); } } while (0)


/* EN: Exercise exact byte layout, signed extremes, malformed input and unchanged output.
 * RU: Проверить точный формат байтов, знаковые границы, отказ и неизменный выход. */
static void codec(void)
{
    StyxRpcInputEvent event, decoded, backup;
    unsigned char bytes[STYXRPC_INPUT_BYTES], original[STYXRPC_INPUT_BYTES];
    for (unsigned i = 0; i < TEST_INPUT_COUNT; ++i)
    {
        test_input_event(1, i, &event);
        CHECK(styxrpc_input_encode(&event, bytes, sizeof(bytes)));
        CHECK(styxrpc_input_decode(bytes, sizeof(bytes), &decoded));
        CHECK(styxrpc_input_encode(&decoded, original, sizeof(original)) && !memcmp(original, bytes, sizeof(bytes)));
    }
    test_input_event(1, 0, &event);
    event.x = INT32_MIN;
    event.y = INT32_MAX;
    CHECK(styxrpc_input_encode(&event, bytes, sizeof(bytes)));
    CHECK(!memcmp(bytes, "DVI1", 4) && bytes[4] == 1 && bytes[5] == 1 &&
        bytes[12] == 0 && bytes[15] == 128 && bytes[16] == 255 && bytes[19] == 127);
    CHECK(styxrpc_input_decode(bytes, sizeof(bytes), &decoded) && decoded.x == INT32_MIN && decoded.y == INT32_MAX);
    backup = decoded;
    bytes[6] = 128;
    CHECK(!styxrpc_input_decode(bytes, sizeof(bytes), &decoded) && !memcmp(&backup, &decoded, sizeof(decoded)));
    CHECK(!styxrpc_input_decode(bytes, sizeof(bytes) - 1, &decoded));
    test_input_event(1, 9, &event);
    CHECK(styxrpc_input_encode(&event, bytes, sizeof(bytes)));
    memcpy(original, bytes, sizeof(bytes));
    event.text[1] = 0; /* Invalid UTF-8/NUL; encode atomic. */
    CHECK(!styxrpc_input_encode(&event, bytes, sizeof(bytes)) && !memcmp(bytes, original, sizeof(bytes)));
    bytes[34] = 1; /* Nonzero padding. */
    CHECK(!styxrpc_input_decode(bytes, sizeof(bytes), &decoded));
}


/* EN: Read event records in deliberately uneven pieces, verify every byte and
 * rejection of writes, wrong offset and a second data open.
 * RU: Прочитать события неровными кусками, проверить каждый байт и отказ
 * записи, неверного смещения, второго открытия. */
static void exercise(StyxClient *session)
{
    StyxRpcVfsFile *ctl = NULL, *data = NULL, *other = NULL;
    unsigned char bytes[STYXRPC_INPUT_BYTES], expected[STYXRPC_INPUT_BYTES];
    char metadata[128];
    size_t used = 0;
    CHECK(styxrpc_vfs_open(session, "input", STYXRPC_FILE_WRITE, &data) != STYXRPC_IO_OK && !data);
    CHECK(styxrpc_vfs_open(session, "inputctl", STYXRPC_FILE_READ, &ctl) == STYXRPC_IO_OK);
    CHECK(styxrpc_vfs_file_read(ctl, 0, metadata, sizeof(metadata), &used) == STYXRPC_IO_OK &&
        used == strlen("enc dvi1\ncontacts 2\n") && !memcmp(metadata, "enc dvi1\ncontacts 2\n", used));
    CHECK(styxrpc_vfs_open(session, "input", STYXRPC_FILE_READ, &data) == STYXRPC_IO_OK);
    CHECK(styxrpc_vfs_open(session, "input", STYXRPC_FILE_READ, &other) != STYXRPC_IO_OK && !other);
    CHECK(styxrpc_vfs_file_read(data, 1, bytes, 2, &used) != STYXRPC_IO_OK && !used);
    uint64_t offset = 0;
    for (unsigned i = 0; i < TEST_INPUT_COUNT; ++i)
    {
        StyxRpcInputEvent event;
        test_input_event(1, i, &event);
        CHECK(styxrpc_input_encode(&event, expected, sizeof(expected)));
        for (unsigned pos = 0; pos < sizeof(bytes);)
        {
            size_t count = sizeof(bytes) - pos;
            if (count > 11)
            {
                count = 11;
            }
            CHECK(styxrpc_vfs_file_read(data, offset, bytes + pos, count, &used) == STYXRPC_IO_OK && used == count);
            pos += used;
            offset += used;
        }
        CHECK(!memcmp(bytes, expected, sizeof(bytes)));
    }
    styxrpc_vfs_close(data, 0);
    styxrpc_vfs_close(ctl, 0);
}


/* EN: CLI serves one data open for mounted test; otherwise separate wire fixture.
 * RU: CLI обслуживает одно открытие для маунта; иначе отдельный wire-тест. */
int main(int argc, char **argv)
{
    if (argc == 2)
    {
        return test_input_serve(atoi(argv[1]), 1);
    }
    codec();
    int fd[2], code;
    CHECK(argc == 1 && !socketpair(AF_UNIX, SOCK_STREAM, 0, fd));
    pid_t pid = fork();
    CHECK(pid >= 0);
    if (!pid)
    {
        close(fd[0]);
        _exit(test_input_serve(fd[1], 1));
    }
    close(fd[1]);
    StyxClient *session = styxclientmountfd(fd[0], 1024, "input-wire", "", 2000, 8);
    CHECK(session);
    exercise(session);
    styxclientshutdown(session);
    styxclientfree(session);
    CHECK(waitpid(pid, &code, 0) == pid && WIFEXITED(code) && !WEXITSTATUS(code));
    puts("PASS DVI1 ordered input wire");
    return 0;
}
