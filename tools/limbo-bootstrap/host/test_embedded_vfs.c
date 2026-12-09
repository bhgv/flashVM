/* Copyright (c) 2026 bhgv
 * EN: Require full compiler products with host files and processes forbidden.
 * RU: Проверить полный результат компилятора при запрете файлов и процессов хоста.
 */
#define _GNU_SOURCE
#include "embedded.h"
#include <linux/filter.h>
#include <linux/seccomp.h>
#include <pthread.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/prctl.h>
#include <sys/syscall.h>

#define TRAP_CALL(number) BPF_JUMP(BPF_JMP | BPF_JEQ | BPF_K, (number), 0, 1), \
                          BPF_STMT(BPF_RET | BPF_K, SECCOMP_RET_TRAP)

static pthread_barrier_t reads; /* Both compiler jobs must reach the VFS callback concurrently. */

typedef struct
{
    const char *header;             /* Distinct bytes for the same virtual include. */
    unsigned char *image;           /* Successful bytecode returned by this worker. */
    size_t size;                    /* Exact bytecode length. */
    int fail;                       /* Worker reported a test failure. */
    int opened;                     /* The initial read has participated in the barrier. */
    int cancelled;                  /* Request cancellation from the next compiler boundary. */
} Fixture;


/* EN: Deny every host file open, filesystem mutation and new process on this thread.
 * RU: Запретить открытия, изменения файлов хоста и новые процессы в этом потоке. */
static int restrict_host(void)
{
    struct sock_filter instructions[] = {
        BPF_STMT(BPF_LD | BPF_W | BPF_ABS, offsetof(struct seccomp_data, nr)),
#ifdef SYS_open
        TRAP_CALL(SYS_open),
#endif
        TRAP_CALL(SYS_openat),
#ifdef SYS_openat2
        TRAP_CALL(SYS_openat2),
#endif
#ifdef SYS_creat
        TRAP_CALL(SYS_creat),
#endif
        TRAP_CALL(SYS_mkdirat),
#ifdef SYS_mkdir
        TRAP_CALL(SYS_mkdir),
#endif
        TRAP_CALL(SYS_unlinkat),
#ifdef SYS_unlink
        TRAP_CALL(SYS_unlink),
#endif
#ifdef SYS_renameat
        TRAP_CALL(SYS_renameat),
#endif
#ifdef SYS_rename
        TRAP_CALL(SYS_rename),
#endif
#ifdef SYS_renameat2
        TRAP_CALL(SYS_renameat2),
#endif
#ifdef SYS_memfd_create
        TRAP_CALL(SYS_memfd_create),
#endif
        TRAP_CALL(SYS_execve),
#ifdef SYS_execveat
        TRAP_CALL(SYS_execveat),
#endif
        TRAP_CALL(SYS_clone),
#ifdef SYS_clone3
        TRAP_CALL(SYS_clone3),
#endif
#ifdef SYS_fork
        TRAP_CALL(SYS_fork),
#endif
#ifdef SYS_vfork
        TRAP_CALL(SYS_vfork),
#endif
        BPF_STMT(BPF_RET | BPF_K, SECCOMP_RET_ALLOW),
    };
    struct sock_fprog program = {sizeof(instructions) / sizeof(*instructions), instructions};
    return prctl(PR_SET_NO_NEW_PRIVS, 1, 0, 0, 0) == 0 &&
        prctl(PR_SET_SECCOMP, SECCOMP_MODE_FILTER, &program) == 0;
}


/* EN: Supply exact copies from the fixture's private virtual source scope.
 * RU: Передать точные копии из закрытого виртуального пространства теста. */
static uint32_t read_source(void *argument, const char *path, unsigned char *bytes)
{
    Fixture *owner = argument;
    const char *source = NULL;
    if (!strcmp(path, "/virtual.b"))
    {
        if (!owner->opened++)
        {
            pthread_barrier_wait(&reads);
        }
        source = "implement Example; include \"values.m\"; "
                 "Example: module { value: fn(): int; }; value(): int { return Value; }";
    }
    else if (!strcmp(path, "/values.m") || !strcmp(path, "/include/limbo/values.m"))
    {
        source = owner->header;
    }
    if (!source)
    {
        return LIMBO_WORKSPACE_ABSENT;
    }
    size_t length = strlen(source);
    memcpy(bytes, source, length);
    return (uint32_t)length;
}


/* EN: Poll the fixture's cancellation state from the compiler boundary.
 * RU: Прочитать состояние отмены на границе компилятора. */
static int cancelled(void *argument)
{
    return ((Fixture *)argument)->cancelled;
}


/* EN: Require successful distinct builds and an exact diagnostic after a failure.
 * RU: Проверить разные успешные сборки и точную диагностику после ошибки. */
static void *worker(void *argument)
{
    Fixture *owner = argument;
    if (!restrict_host())
    {
        perror("cannot enforce compiler syscall boundary");
        owner->fail = 1;
        pthread_barrier_wait(&reads);
        return NULL;
    }
    LimboEmbeddedResult result;
    int status = limbo_embedded_compile("/virtual.b", 0, 0, read_source, cancelled, owner, &result);
    const unsigned char magic[] = {0xc0, 0x0c, 0x80, 0x40};
    if (status || result.image_size < sizeof(magic) ||
        memcmp(result.image, magic, sizeof(magic)) || result.symbols_size < 15)
    {
        fprintf(stderr, "embedded VFS build failed (%d): %s\n", status, result.log);
        owner->fail = 1;
    }
    owner->image = result.image;
    owner->size = result.image_size;
    free(result.symbols);
    owner->header = "Value: con ;";
    status = limbo_embedded_compile("/virtual.b", 0, 0, read_source, cancelled, owner, &result);
    if (status != LimboEmbeddedSource || result.image || result.symbols || result.line != 1 ||
        strstr(result.path, "values.m") == NULL || result.offset < 0)
    {
        fprintf(stderr, "embedded VFS diagnostic was lost: %s\n", result.log);
        owner->fail = 1;
    }
    owner->cancelled = 1;
    status = limbo_embedded_compile("/virtual.b", 0, 0, read_source, cancelled, owner, &result);
    if (status != LimboEmbeddedStopped || result.image || result.symbols)
    {
        fputs("cancelled compile published a product\n", stderr);
        owner->fail = 1;
    }
    return NULL;
}


/* EN: Compare two concurrent VFS scopes with the same filenames and distinct contents.
 * RU: Сравнить параллельные пространства VFS с одинаковыми именами и разными данными. */
int main(void)
{
    Fixture first = {.header = "Value: con 73;"};
    Fixture second = {.header = "Value: con 79;"};
    pthread_t owner;
    if (pthread_barrier_init(&reads, NULL, 2) || pthread_create(&owner, NULL, worker, &first))
    {
        return 1;
    }
    worker(&second);
    pthread_join(owner, NULL);
    pthread_barrier_destroy(&reads);
    int ok = !first.fail && !second.fail &&
        (first.size != second.size || memcmp(first.image, second.image, first.size));
    free(first.image);
    free(second.image);
    if (ok)
    {
        puts("PASS embedded NC64: independent VFS scopes, diagnostics and cancellation with host I/O forbidden");
    }
    return !ok;
}
