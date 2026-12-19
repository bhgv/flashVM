/* Copyright (c) 2026 bhgv
 * EN: Read and acknowledge the local reports written by the IDE processes.
 * RU: Читать и отмечать просмотренными локальные отчёты процессов IDE.
 */
#define _POSIX_C_SOURCE 200809L /* Open private local state without following its file links. */
#include "player_crash_reports.h"
#include "../../../common/debug/ide_report.h"
#include "flashvm/function.h"
#include "flashvm/standard.h"
#include "flashvm/utf8.h"
#include <fcntl.h>
#include <string.h>
#include <sys/stat.h>


/* EN: Read up to limit bytes from one fixed slot into bytes. Ignore unavailable,
 * empty and nonregular files. No descriptor escapes the call.
 * RU: Прочитать до limit байтов фиксированного файла в bytes. Пропустить
 * недоступные, пустые и специальные файлы. Дескриптор закрывается до возврата. */
size_t fvm_player_read_report_slot(const char *slot, char *bytes, size_t limit)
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


/* EN: Compare the native report's engine and timestamp. A later crash can
 * replace the raw slot while an earlier launcher is saving its annotations.
 * RU: Сверить движок и время отчётов. Новый сбой может заменить исходный файл,
 * пока предыдущий лаунчер сохраняет расшифровку. */
static int same_native_report(const char *raw, size_t raw_size, const char *resolved, size_t resolved_size)
{
    const char *first = (const char *)memchr(raw, '\n', raw_size);
    const char *second;
    size_t header_size;
    if (!first)
    {
        return 0;
    }
    second = (const char *)memchr(first + 1, '\n', raw_size - (size_t)(first + 1 - raw));
    if (!second)
    {
        return 0;
    }
    header_size = (size_t)(second + 1 - raw);
    return resolved_size > header_size && !memcmp(raw, resolved, header_size);
}


/* EN: Replace damaged UTF-8 bytes in the displayed copy and keep saved bytes on disk.
 * RU: Заменить повреждённые байты UTF-8 в отображаемой копии и сохранить файл. */
static void report_utf8(char *text, size_t size)
{
    size_t at = 0, characters;
    unsigned long scalar;
    if (fvm_utf8_validate(text, size, &characters) == FVM_UTF8_OK)
    {
        return;
    }
    while (at < size)
    {
        if (fvm_utf8_read(text, size, &at, &scalar) != FVM_UTF8_OK)
        {
            text[at++] = '?';
        }
    }
}


/* [GC:] EN: Return an owned AS string containing the current pending report.
 * No arguments. Empty or acknowledged slots return undefined. Context and out
 * belong to this player thread. Receiver and state are unused.
 * RU: Вернуть строку AS с текущим отчётом. Аргументов нет. Для пустого или
 * просмотренного отчёта вернуть undefined. context и out принадлежат плееру. */
static FVM_Result read_report(FVM_Context *context, FVM_Object *receiver, unsigned count,
                             const FVM_Value *args, FVM_Value *out, void *state)
{
    const char *slots[] = {IDE_REPORT_EXIT, IDE_REPORT_NATIVE_FLASH, IDE_REPORT_NATIVE_DIS,
        IDE_REPORT_FLASH, IDE_REPORT_DIS, IDE_REPORT_FLASH_WORKER, IDE_REPORT_THREADS_FLASH, IDE_REPORT_THREADS_DIS};
    const char *resolved_slots[] = {NULL, IDE_REPORT_SYMBOLS_FLASH, IDE_REPORT_SYMBOLS_DIS};
    static const char truncated[] = "\n[Report limit reached. See saved files for full text.]\n";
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
    {
        char path[IDE_REPORT_PATH];
        if (!ide_report_path(path, IDE_REPORT_FLASH))
        {
            out->type = FVM_VALUE_NULL;
            return FVM_OK;
        }
    }
    for (i = 0; i < sizeof(slots) / sizeof(*slots); ++i)
    {
        const size_t room = sizeof(combined) - sizeof(truncated) - size - 1;
        size_t added = fvm_player_read_report_slot(slots[i], combined + size, room);
        if (added && i < sizeof(resolved_slots) / sizeof(*resolved_slots) && resolved_slots[i])
        {
            const size_t resolved = fvm_player_read_report_slot(resolved_slots[i], seen, room);
            if (same_native_report(combined + size, added, seen, resolved))
            {
                memcpy(combined + size, seen, resolved);
                added = resolved;
            }
        }
        if (added)
        {
            size += added;
            if (added == room)
            {
                memcpy(combined + size, truncated, sizeof(truncated) - 1);
                size += sizeof(truncated) - 1;
                break;
            }
            combined[size++] = '\n';
        }
    }
    report_utf8(combined, size);
    if (size && (fvm_player_read_report_slot(IDE_REPORT_SEEN, seen, size + 1) != size || memcmp(combined, seen, size)) &&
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
FVM_Result fvm_player_crash_reports_install(FVM_Context *context, FVM_Object *host, int terminal)
{
    char path[IDE_REPORT_PATH];
    FVM_Result result = FVM_OK;
    if (terminal || ide_report_path(path, IDE_REPORT_FLASH))
    {
        result = fvm_object_define_method_rooted(context, host, "readCrashReport", read_report, NULL, NULL);
        if (result == FVM_OK)
        {
            result = fvm_object_define_method_rooted(context, host, "dismissCrashReport", dismiss_report, NULL, NULL);
        }
    }
    return result;
}
