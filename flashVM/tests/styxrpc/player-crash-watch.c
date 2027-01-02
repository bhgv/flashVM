/* Copyright (c) 2026 bhgv
 * EN: Verify OS notification, quiet idle and acknowledgment filtering.
 * RU: Проверить уведомление ОС, спокойный простой и фильтр отметок просмотра.
 */
#define _POSIX_C_SOURCE 200809L
#include "../../src/styxrpc/player_crash_reports.h"
#define IDE_REPORT_NAMES_ONLY
#include "../../../common/debug/ide_report.h"
#include <poll.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#define CHECK(test) do { if (!(test)) { fprintf(stderr, "line %d: %s\n", __LINE__, #test); exit(1); } } while (0)

/* EN: Publish a wake without accessing any VM.
 * RU: Опубликовать пробуждение без доступа к VM. */
static void notify(void *state)
{
    int *fd = state;
    const char ready = 1;
    CHECK(write(*fd, &ready, 1) == 1);
}


int main(void)
{
    char directory[] = "/tmp/fvm-report-watch-XXXXXX";
    char pending[256], report[256], seen[256];
    struct pollfd wake;
    int fd[2];
    FILE *file;
    char byte;
    CHECK(mkdtemp(directory));
    CHECK(!setenv(IDE_REPORT_DIR, directory, 1));
    CHECK(!pipe(fd));
    wake.fd = fd[0];
    wake.events = POLLIN;
    fvm_player_crash_watch_start(notify, &fd[1]);
    CHECK(fvm_player_crash_watch_revision() == 0);
    CHECK(poll(&wake, 1, 150) == 0);
    CHECK(snprintf(pending, sizeof(pending), "%s/.report.tmp", directory) > 0);
    CHECK(snprintf(report, sizeof(report), "%s/%s", directory, IDE_REPORT_FLASH) > 0);
    CHECK(snprintf(seen, sizeof(seen), "%s/%s", directory, IDE_REPORT_SEEN) > 0);
    file = fopen(pending, "w");
    CHECK(file && fputs("new fault\n", file) >= 0 && !fclose(file));
    CHECK(poll(&wake, 1, 100) == 0);
    CHECK(!rename(pending, report));
    CHECK(poll(&wake, 1, 2000) == 1 && read(fd[0], &byte, 1) == 1);
    CHECK(fvm_player_crash_watch_revision() == 1);
    file = fopen(seen, "w");
    CHECK(file && fputs("ack\n", file) >= 0 && !fclose(file));
    CHECK(poll(&wake, 1, 150) == 0 && fvm_player_crash_watch_revision() == 1);
    fvm_player_crash_watch_stop();
    CHECK(fvm_player_crash_watch_revision() < 0);
    close(fd[0]);
    close(fd[1]);
    CHECK(!unlink(seen) && !unlink(report) && !rmdir(directory));
    puts("PASS crash publication wakes once, idle and acknowledgment stay quiet");
    return 0;
}
