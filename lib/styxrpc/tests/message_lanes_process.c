/* Copyright (c) 2026 bhgv
 * EN: Run and verify the two-process adaptive message tests over a real TCP mount.
 * RU: Запустить и проверить двухпроцессные тесты адаптивных сообщений через TCP.
 */
#include "message_lanes_fixture.h"
#include "drivers/posix/tcp.h"
#include <openssl/rand.h>
#include <stdio.h>
#include <sys/wait.h>
#include <unistd.h>


/* EN: Check each independent process's count, evidence of reordering and fallback.
 * RU: Проверить в каждом процессе счётчики, обгон и переход на основной порт. */
static int verify(Fixture *fixture, int good)
{
    styxrpc_message_lanes_close(fixture->lanes);
    unsigned expected = fixture->mode == COUNT_PRESSURE || fixture->mode == PARALLEL_RUN ? 2 : 1;
    if (fixture->mode < REFUSAL)
    {
        good = good && fixture->invites == expected && fixture->finishes == expected &&
            fixture->overtakes == expected && fixture->unrelated == expected;
    }
    if (fixture->mode == REFUSAL)
    {
        good = good && fixture->refusals == (unsigned)!fixture->provider &&
            fixture->invites == (unsigned)fixture->provider && !fixture->finishes;
    }
    if (fixture->mode == WRONG_KEY)
    {
        good = good && fixture->invites == 1 && fixture->aborts >= 1 && !fixture->finishes &&
            fixture->overtakes == 1;
    }
    if (fixture->mode == NO_PRESSURE)
    {
        good = good && !fixture->invites && !fixture->finishes && !fixture->overtakes;
    }
    if (fixture->mode == MISSING_REPLY)
    {
        good = good && fixture->drops == (unsigned)fixture->provider &&
            fixture->invites == (unsigned)fixture->provider && !fixture->finishes;
    }
    if (fixture->mode == RTT_PRESSURE)
    {
        good = good && fixture->echoes != 0 && fixture->invites == 1 && fixture->finishes == 1;
    }
    if (fixture->mode == PARALLEL_RUN)
    {
        good = good && fixture->peak_lanes == 2 && fixture->aborts == 1 && fixture->invites == 4 &&
            fixture->finishes == 3 && fixture->unrelated == TOTAL && fixture->peer_limit == 2;
    }
    if (fixture->mode == STAGING_PRESSURE)
    {
        good = good && fixture->invites == 2 && fixture->refusals == 1 && fixture->finishes == 1 &&
            fixture->peak_lanes == 1 && !fixture->aborts;
    }
    if (fixture->mode == SINGLE_PEER || fixture->mode == ASYMMETRIC)
    {
        uint32_t limit = fixture->mode == SINGLE_PEER ? 0 : fixture->provider ? 2U : 1U;
        good = good && fixture->peer_limit == limit && fixture->peak_lanes == 1 &&
            !fixture->aborts && !fixture->refusals;
    }
    unsigned light = expected * (fixture->mode >= PARALLEL_RUN ? TOTAL : 1U);
    good = good && !fixture->failed && fixture->heavy == expected * TOTAL && fixture->light == light;
    if (!good)
    {
        fprintf(stderr, "mode=%d provider=%d heavy=%llu light=%llu invite=%u done=%u overtake=%u "
            "other=%u abort=%u refusal=%u peak=%u peer_limit=%u\n", fixture->mode, fixture->provider,
            (unsigned long long)fixture->heavy, (unsigned long long)fixture->light,
            fixture->invites, fixture->finishes, fixture->overtakes, fixture->unrelated,
            fixture->aborts, fixture->refusals, fixture->peak_lanes, fixture->peer_limit);
    }
    return good;
}


/* EN: Fork independent peers, then use an ordinary mounted TCP session as the base carrier.
 * RU: Запустить независимые процессы с обычной TCP-сессией для основного порта. */
static int run(int mode)
{
    unsigned char key[STYXRPC_BULK_TCP_KEY_BYTES];
    unsigned port;
    if (RAND_bytes(key, sizeof(key)) != 1)
    {
        return 0;
    }
    int listener = phytcplisten("127.0.0.1", "0", &port);
    if (listener < 0)
    {
        return 0;
    }
    pid_t pid = fork();
    Fixture fixture = {.mode = mode, .provider = pid == 0};
    if (pid == 0)
    {
        int fd = phytcpaccept(listener);
        close(listener);
        if (mode == WRONG_KEY)
        {
            key[0] ^= 0x80;
        }
        _exit(verify(&fixture, lanes_test_serve(&fixture, fd, key)) ? 0 : 1);
    }
    close(listener);
    if (pid < 0)
    {
        return 0;
    }
    char service[16];
    snprintf(service, sizeof(service), "%u", port);
    int fd = phytcpdial("127.0.0.1", service, 2000);
    int good = verify(&fixture, lanes_test_call(&fixture, fd, key));
    int status;
    int child_ok = waitpid(pid, &status, 0) == pid && WIFEXITED(status) && WEXITSTATUS(status) == 0;
    return good && child_ok;
}


/* EN: Run the isolated pressure, repeat, refusal and transport-failure cases.
 * RU: Выполнить сценарии порогов, повтора, отказа и сбоя транспорта. */
int main(void)
{
    for (int mode = COUNT_PRESSURE; mode <= ASYMMETRIC; ++mode)
    {
        if (!run(mode))
        {
            return 1;
        }
    }
    puts("PASS UniBus adaptive lanes, simultaneous tags, fault isolation, fallback and peer capacity");
    return 0;
}
