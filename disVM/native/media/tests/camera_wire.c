/* Copyright (c) 2026 bhgv
 * EN: Ordinary camera files through real Styx transport and separate provider.
 * RU: Обычные файлы камеры через настоящий транспорт Styx и отдельный провайдер.
 */
#define _POSIX_C_SOURCE 200809L
#include "camera_fixture.h"
#include "styxrpc/vfs_client.h"
#include "client.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <unistd.h>

#define CHECK(test) do { if (!(test)) { fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #test); exit(1); } } while (0)


/* EN: Read both complete frames in uneven chunks through one ordinary fid,
 * reject stale offsets and writes, check exact ctl and independent observation.
 * RU: Прочитать два кадра неравными частями через обычный fid, отклонить
 * устаревшие смещения и запись, проверить ctl и наблюдение. */
static void exercise(StyxClient *session)
{
    StyxRpcVfsFile *ctl = NULL;
    StyxRpcVfsFile *data = NULL;
    char actual[128], expected[128];
    size_t used = 0;
    unsigned char status = 0;
    CHECK(styxrpc_vfs_open(session, "camera", STYXRPC_FILE_WRITE, &data) != STYXRPC_IO_OK && !data);
    CHECK(styxrpc_vfs_open(session, "cameractl", STYXRPC_FILE_READ, &ctl) == STYXRPC_IO_OK);
    int length = snprintf(expected, sizeof(expected), STYXRPC_CAMERA_CTL_FORMAT, TEST_CAMERA_WIDTH, TEST_CAMERA_HEIGHT);
    CHECK(styxrpc_vfs_file_read(ctl, 0, actual, sizeof(actual), &used) == STYXRPC_IO_OK &&
        used == (size_t)length && !memcmp(actual, expected, used));
    CHECK(styxrpc_vfs_open(session, "camera", STYXRPC_FILE_READ, &data) == STYXRPC_IO_OK);
    CHECK(styxrpc_vfs_file_read(ctl, STYXRPC_CAMERA_CTL_RETIRE_OFFSET, &status, 1, &used) == STYXRPC_IO_OK &&
        used == 1 && status == STYXRPC_CAMERA_CTL_IDLE);
    unsigned char bytes[257];
    CHECK(styxrpc_vfs_file_read(data, 1, bytes, 2, &used) != STYXRPC_IO_OK && !used);
    size_t offset = 0;
    while (offset < 2 * TEST_CAMERA_BYTES)
    {
        size_t count = 2 * TEST_CAMERA_BYTES - offset;
        if (count > sizeof(bytes))
        {
            count = sizeof(bytes);
        }
        CHECK(styxrpc_vfs_file_read(data, offset, bytes, count, &used) == STYXRPC_IO_OK && used == count);
        size_t i;
        for (i = 0; i < used; ++i)
        {
            CHECK(bytes[i] == test_camera_byte(1, (offset + i) / TEST_CAMERA_BYTES, (offset + i) % TEST_CAMERA_BYTES));
        }
        offset += used;
    }
    styxrpc_vfs_close(data, 0);
    styxrpc_vfs_close(ctl, 0);
}


/* EN: CLI with delegated fd for mounted DisVM, or standalone parent/provider test.
 * RU: CLI с выданным fd для маунта DisVM либо собственный тест родителя/провайдера. */
int main(int argc, char **argv)
{
    if (argc == 2)
    {
        return test_camera_serve(atoi(argv[1]), 1);
    }
    int fd[2], code;
    CHECK(argc == 1 && !socketpair(AF_UNIX, SOCK_STREAM, 0, fd));
    pid_t pid = fork();
    CHECK(pid >= 0);
    if (!pid)
    {
        close(fd[0]);
        _exit(test_camera_serve(fd[1], 1));
    }
    close(fd[1]);
    StyxClient *session = styxclientmountfd(fd[0], 1024, "camera-test", "", 2000, 8);
    CHECK(session);
    exercise(session);
    styxclientshutdown(session);
    styxclientfree(session);
    CHECK(waitpid(pid, &code, 0) == pid && WIFEXITED(code) && !WEXITSTATUS(code));
    puts("PASS camera wire");
    return 0;
}
