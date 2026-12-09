/* Copyright (c) 2026 bhgv
 * EN: Read and acknowledge the local reports written by the IDE processes.
 * RU: Читать и отмечать просмотренными локальные отчёты процессов IDE.
 */
#define _POSIX_C_SOURCE 200809L /* Open private local state without following its file links. */
#include "player_crash_reports.h"
#include "../../../common/debug/ide_report.h"
#include "flashvm/function.h"
#include "flashvm/standard.h"
#include <fcntl.h>
#include <string.h>
#include <sys/stat.h>


/* EN: Read up to limit bytes from one fixed slot into bytes. Ignore unavailable,
 * empty and nonregular files. No descriptor escapes the call.
 * RU: Прочитать до limit байтов фиксированного файла в bytes. Пропустить
 * недоступные, пустые и специальные файлы. Дескриптор закрывается до возврата. */
static size_t read_slot(const char *slot, char *bytes, size_t limit)
{
    char path[IDE_REPORT_PATH];
    struct stat status;
    size_t size = 0;
    int fd;
    if (!ide_report_path(path, slot))
    {
        return 0;
    }
    fd = open(path, O_RDONLY | O_NOFOLLOW | O_NONBLOCK);
    if (fd < 0)
    {
        return 0;
    }
    if (!fstat(fd, &status) && S_ISREG(status.st_mode))
    {
        FILE *input = fdopen(fd, "rb");
        if (input)
        {
            size = fread(bytes, 1, limit, input);
            if (ferror(input) || memchr(bytes, 0, size))
            {
                size = 0;
            }
            fclose(input);
            return size;
        }
    }
    close(fd);
    return 0;
}


/* [GC:] EN: Return an owned AS string containing the current pending report.
 * No arguments. Empty or acknowledged slots return undefined. Context and out
 * belong to this player thread. Receiver and state are unused.
 * RU: Вернуть строку AS с текущим отчётом. Аргументов нет. Для пустого или
 * просмотренного отчёта вернуть undefined. context и out принадлежат плееру. */
static FVM_Result read_report(FVM_Context *context, FVM_Object *receiver, unsigned count,
                             const FVM_Value *args, FVM_Value *out, void *state)
{
    const char *slots[] = {IDE_REPORT_EXIT, IDE_REPORT_FLASH, IDE_REPORT_DIS};
    char combined[IDE_REPORT_LIMIT], seen[IDE_REPORT_LIMIT];
    FVM_Value text;
    size_t i, size = 0;
    (void)receiver;
    (void)args;
    (void)state;
    fvm_value_undefined(out);
    if (count)
    {
        return FVM_INVALID_ARGUMENT;
    }
    for (i = 0; i < sizeof(slots) / sizeof(*slots); ++i)
    {
        const size_t added = read_slot(slots[i], combined + size, sizeof(combined) - size - 2);
        if (added)
        {
            size += added;
            combined[size++] = '\n';
        }
    }
    if (size && (read_slot(IDE_REPORT_SEEN, seen, size + 1) != size || memcmp(combined, seen, size)) &&
        fvm_value_string_bytes(&text, combined, size) == FVM_OK)
    {
        return fvm_value_to_string(context, &text, out);
    }
    return FVM_OK;
}


/* EN: Remember the exact displayed text passed in args and return undefined.
 * A newer report remains pending even if it arrived before this click.
 * RU: Запомнить показанный текст из args и вернуть undefined.
 * Новый отчёт останется непросмотренным, даже если появился до щелчка. */
static FVM_Result dismiss_report(FVM_Context *context, FVM_Object *receiver, unsigned count,
                                const FVM_Value *args, FVM_Value *out, void *state)
{
    (void)context;
    (void)receiver;
    (void)state;
    fvm_value_undefined(out);
    if (count != 1 || args->type != FVM_VALUE_STRING)
    {
        return FVM_INVALID_ARGUMENT;
    }
    ide_report_save(IDE_REPORT_SEEN, args->string, fvm_value_string_size(args), 0);
    return FVM_OK;
}


/* EN/RU: See player_crash_reports.h. / См. player_crash_reports.h. */
FVM_Result fvm_player_crash_reports_install(FVM_Context *context, FVM_Object *host)
{
    char path[IDE_REPORT_PATH];
    FVM_Result result = FVM_OK;
    if (ide_report_path(path, IDE_REPORT_FLASH))
    {
        result = fvm_object_define_method_rooted(context, host, "readCrashReport", read_report, NULL, NULL);
        if (result == FVM_OK)
        {
            result = fvm_object_define_method_rooted(context, host, "dismissCrashReport", dismiss_report, NULL, NULL);
        }
    }
    return result;
}
