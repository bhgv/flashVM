/* Copyright (c) 2026 bhgv
 * EN: Launch named DisVM jobs through the native Styx API and verify reverse resources.
 * RU: Запуск именованных программ DisVM через нативный Styx API и проверка встречных ресурсов.
 */
#define _POSIX_C_SOURCE 200809L
#include "session-test.h"
#include "styxrpc/launch.h"
#include "styxrpc/vfs_client.h"
#include <stdio.h>
#include <time.h>

#define CONTEXT_PID 42U         /* Test-scoped reverse authority. */
#define CONTEXT_INITIAL 41      /* Initial caller-owned variable value. */
#define CONTEXT_GUEST_FD 7U     /* Write-only descriptor delegated by the host. */
#define LAUNCH_POLL_TRIES 300U   /* Finite receipt poll attempts. */

/* EN: Return the test count owned by the reverse server thread.
 * RU: Выдать тестовую переменную из потока встречного сервера. */
static int read_count(void *state, int32_t *value)
{
    *value = ((TestLaunchContext *)state)->value;
    return 1;
}


/* EN: Store the checked signed value on the reverse server thread.
 * RU: Записать проверенное целое в потоке встречного сервера. */
static int write_count(void *state, int32_t value)
{
    ((TestLaunchContext *)state)->value = value;
    return 1;
}


/* EN: Provide the single fixed VFS marker byte at offset zero.
 * RU: Выдать один фиксированный байт VFS с нулевого смещения. */
static int read_marker(void *state, uint64_t offset, void *bytes, size_t capacity, size_t *size)
{
    (void)state;
    *size = !offset && capacity ? 1 : 0;
    if (*size)
    {
        *(unsigned char *)bytes = 'C';
    }
    return 1;
}


/* EN: Accept the one-byte guest descriptor report.
 * RU: Принять однобайтовый отчёт гостя по выданному дескриптору. */
static int write_output(void *state, uint64_t offset, const void *bytes, size_t count, size_t *size)
{
    if (offset || count != 1)
    {
        return 0;
    }
    ((TestLaunchContext *)state)->output = *(const unsigned char *)bytes;
    *size = count;
    return 1;
}


/* EN: Notify the client test thread after the guest enters its cancellation checkpoint.
 * RU: Уведомить поток клиента после входа гостя в контрольную точку отмены. */
static int write_parked(void *state, uint64_t offset, const void *bytes, size_t count, size_t *size)
{
    if (offset || count != 1 || *(const unsigned char *)bytes != 'P')
    {
        return 0;
    }
    __atomic_store_n(&((TestLaunchContext *)state)->parked, 1, __ATOMIC_RELEASE);
    *size = count;
    return 1;
}


/* EN/RU: See session-test.h. / См. session-test.h. */
int test_launch_resources(StyxRpcPrograms *programs, TestLaunchContext *state)
{
    const StyxIntVariable variable = {state, read_count, write_count};
    const StyxRpcResource marker = {NULL, NULL, read_marker, NULL, NULL};
    const StyxRpcResource output = {state, NULL, NULL, write_output, NULL};
    const StyxRpcResource parked = {state, NULL, NULL, write_parked, NULL};
    state->value = CONTEXT_INITIAL;
    return styxrpc_program_add(programs, CONTEXT_PID) &&
        styxrpc_program_int(programs, CONTEXT_PID, "count", &variable) &&
        styxrpc_program_file(programs, CONTEXT_PID, "marker", STYXRPC_READ, 1, &marker) &&
        styxrpc_program_file(programs, CONTEXT_PID, "parked", STYXRPC_WRITE, 0, &parked) &&
        styxrpc_program_fd(programs, CONTEXT_PID, CONTEXT_GUEST_FD, STYXRPC_WRITE, 0, &output);
}


/* EN: Submit counted startup bytes on client and transfer the receipt fid to out.
 * RU: Передать стартовые байты с длиной через client и выдать fid квитанции в out. */
static StyxRpcLaunchStatus submit(struct StyxClient *client, const StyxRpcProgram *program,
    const char *name, const char *text, size_t length, struct StyxFid **out)
{
    unsigned char frame[STYXRPC_NAMED_FRAME_MAX];
    return styxrpc_launch_named(client, name, program, text, length, frame, sizeof(frame), out);
}


/* EN: Wait for a final status or a finite timeout, leaving the borrowed fid open.
 * RU: Дождаться конечного статуса или тайм-аута, оставив заимствованный fid открытым. */
static int completion(struct StyxFid *fid, StyxRpcLaunchStatus expected)
{
    const struct timespec pause = {0, 10000000};
    for (unsigned i = 0; i < LAUNCH_POLL_TRIES; ++i)
    {
        StyxRpcLaunchStatus status = styxrpc_launch_named_status(fid);
        if (status != STYXRPC_LAUNCH_PENDING)
        {
            return status == expected;
        }
        nanosleep(&pause, NULL);
    }
    return 0;
}


/* EN: Check exact cancellation with another successful launch while the first is pending.
 * RU: Проверить отмену точного запуска, выполнив второй, пока первый ожидает. */
static int exercise_jobs(struct StyxClient *client, const StyxRpcProgram *program, TestLaunchContext *state)
{
    const struct timespec pause = {0, 10000000};
    const char args[] = {'A', 0, 'B'};
    struct StyxFid *parked = NULL, *complete = NULL, *failed = NULL, *rejected = NULL;
    if (submit(client, program, "park.dis", "park", 4, &parked) != STYXRPC_LAUNCH_PENDING)
    {
        fputs("Parked launch admission failed\n", stderr);
        return 0;
    }
    for (unsigned i = 0; i < LAUNCH_POLL_TRIES && !__atomic_load_n(&state->parked, __ATOMIC_ACQUIRE); ++i)
    {
        nanosleep(&pause, NULL);
    }
    int ok = __atomic_load_n(&state->parked, __ATOMIC_ACQUIRE) &&
        submit(client, program, "context.dis", args, sizeof(args), &complete) == STYXRPC_LAUNCH_PENDING &&
        completion(complete, STYXRPC_LAUNCH_OK) && styxrpc_launch_named_status(parked) == STYXRPC_LAUNCH_PENDING;
    styxrpc_launch_named_close(&parked);
    styxrpc_launch_named_close(&complete);
    ok = ok && !parked && !complete &&
        submit(client, program, "context.dis", "invalid", 7, &failed) == STYXRPC_LAUNCH_PENDING &&
        completion(failed, STYXRPC_LAUNCH_FAILED) &&
        submit(client, program, "../context.dis", "", 0, &rejected) == STYXRPC_LAUNCH_NOT_SENT && !rejected;
    styxrpc_launch_named_close(&failed);
    styxrpc_launch_named_close(&rejected);
    if (!ok)
    {
        fputs("Concurrent named launch or exact cancellation failed\n", stderr);
    }
    return ok;
}


/* EN/RU: See session-test.h. / См. session-test.h. */
int test_launch_call(FVM_Context *context, FVM_StyxRpcSession *binding, struct StyxClient *client,
    TestLaunchContext *state)
{
    const StyxRpcProgram program = {CONTEXT_PID, 0, 0};
    FVM_Value object, path, metadata, directory;
    StyxRpcFileInfo profile;
    int present;
    int ok = fvm_styxrpc_session_bind(context, binding, client, &program, &object) == FVM_OK &&
        fvm_set_global(context, "r", &object) == FVM_OK &&
        fvm_value_string(&path, "programs") == FVM_OK &&
        fvm_object_call(context, object.object, "stat", 1, &path, &metadata) == FVM_OK &&
        metadata.type == FVM_VALUE_OBJECT &&
        fvm_object_get(context, metadata.object, "4", &directory) == FVM_OK &&
        directory.type == FVM_VALUE_BOOLEAN && directory.boolean &&
        styxrpc_vfs_stat(client, ".interface", &profile) == STYXRPC_IO_NOT_OPEN &&
        fvm_object_has_own(context, object.object, "launch", &present) == FVM_OK && !present &&
        exercise_jobs(client, &program, state);
    fvm_styxrpc_session_close(binding);
    return ok;
}
