/* Copyright (c) 2026 bhgv
 * EN: Publish a complete, private DesktopIDE report from either native VM.
 * RU: Сохранять полный закрытый отчёт DesktopIDE из любой из двух VM.
 */
#ifndef FVM_IDE_REPORT_H
#define FVM_IDE_REPORT_H /* Private Unix desktop state. */

#define IDE_REPORT_PATH 4096 /* Native path buffer including the report filename. */
#define IDE_REPORT_LIMIT 65536U /* Maximum combined text handed to the desktop. */
#define IDE_REPORT_DIR "FVM_IDE_CRASH_DIR" /* Absolute launcher-selected state directory. */
#define IDE_REPORT_FLASH "flashvm.txt" /* Latest owner failure from FlashVM. */
#define IDE_REPORT_FLASH_WORKER "flashvm-worker.txt" /* Latest detached worker failure from FlashVM. */
#define IDE_REPORT_DIS "disvm.txt" /* Latest script report from DisVM. */
#define IDE_REPORT_EXIT "exit.txt" /* Latest abnormal OS process exit. */
#define IDE_REPORT_NATIVE_FLASH "native-flashvm.txt" /* Latest native stack from FlashVM. */
#define IDE_REPORT_NATIVE_DIS "native-disvm.txt" /* Latest native stack from DisVM. */
#define IDE_REPORT_SYMBOLS_FLASH "native-flashvm-symbolized.txt" /* Source frames resolved after exit. */
#define IDE_REPORT_SYMBOLS_DIS "native-disvm-symbolized.txt" /* Source frames resolved after exit. */
#define IDE_REPORT_NATIVE_FRAMES 24U /* Maximum native frames captured in one stack. */
#define IDE_REPORT_THREADS_FLASH "threads-flashvm.txt" /* Latest FlashVM thread snapshot. */
#define IDE_REPORT_THREADS_DIS "threads-disvm.txt" /* Latest DisVM thread snapshot. */
#define IDE_REPORT_SEEN "dismissed.txt" /* Exact combined report dismissed in the UI. */


#ifndef IDE_REPORT_NAMES_ONLY
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>
/* EN: Return a checked absolute path to the fixed state slot, or zero when
 * storage is disabled. path is a caller-owned buffer of IDE_REPORT_PATH bytes.
 * RU: Записать абсолютный путь к фиксированному файлу либо вернуть ноль,
 * если сохранение отключено. path — буфер вызывающего на IDE_REPORT_PATH байт. */
static int ide_report_path(char *path, const char *name)
{
    const char *directory = getenv(IDE_REPORT_DIR);
    int count;
    if (!directory || directory[0] != '/')
    {
        return 0;
    }
    count = snprintf(path, IDE_REPORT_PATH, "%s/%s", directory, name);
    return count > 0 && count < IDE_REPORT_PATH;
}


#ifndef IDE_REPORT_PATH_ONLY
/* EN: Replace name atomically with size borrowed bytes. With stamp, prepend
 * the report time so recurrent errors can be shown again. Storage is best effort.
 * RU: Атомарно заменить name данными из size заимствованных байтов. При stamp
 * добавить время, чтобы вновь показать повторную ошибку. Ошибка записи допустима. */
static void ide_report_save(const char *name, const char *text, size_t size, int stamp)
{
    char path[IDE_REPORT_PATH], temporary[IDE_REPORT_PATH];
    FILE *stream;
    int fd, ok;
    if (size >= IDE_REPORT_LIMIT || !ide_report_path(path, name) ||
        !ide_report_path(temporary, ".report.XXXXXX"))
    {
        return;
    }
    fd = mkstemp(temporary);
    if (fd < 0)
    {
        return;
    }
    stream = fdopen(fd, "wb");
    if (!stream)
    {
        close(fd);
        unlink(temporary);
        return;
    }
    ok = 1;
    if (stamp)
    {
        struct timespec now;
        if (!clock_gettime(CLOCK_REALTIME, &now))
        {
            ok = fprintf(stream, "Report time (Unix) %ld.%09ld\n", (long)now.tv_sec, now.tv_nsec) > 0;
        }
    }
    ok = ok && fwrite(text, 1, size, stream) == size;
    if (fclose(stream) || !ok || rename(temporary, path))
    {
        unlink(temporary);
    }
}
#endif
#endif
#endif
