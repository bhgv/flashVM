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

static const char *const report_slots[][3] = { /* Raw report, optional symbols, and raw acknowledgment. */
    {IDE_REPORT_EXIT, NULL, "seen-exit.txt"},
    {IDE_REPORT_NATIVE_FLASH, IDE_REPORT_SYMBOLS_FLASH, "seen-native-flashvm.txt"},
    {IDE_REPORT_NATIVE_DIS, IDE_REPORT_SYMBOLS_DIS, "seen-native-disvm.txt"},
    {IDE_REPORT_FLASH, NULL, "seen-flashvm.txt"},
    {IDE_REPORT_DIS, NULL, "seen-disvm.txt"},
    {IDE_REPORT_FLASH_WORKER, NULL, "seen-flashvm-worker.txt"},
    {IDE_REPORT_THREADS_FLASH, NULL, "seen-threads-flashvm.txt"},
    {IDE_REPORT_THREADS_DIS, NULL, "seen-threads-disvm.txt"},
};
static const char truncated[] = "\n[Report limit reached. See saved files for full text.]\n"; /* Displayed after a capped slot. */
#define REPORT_SLOT_LIMIT (IDE_REPORT_LIMIT - sizeof(truncated) - 1U) /* Reserve the marker and section separator. */


/* EN: Own one slot's bounded raw and optionally symbolized diagnostic.
 * RU: Содержит ограниченный исходный отчёт и его расшифровку при наличии. */
typedef struct ReportText
{
    char raw[REPORT_SLOT_LIMIT + 1U];       /* Raw bytes used to acknowledge this exact revision. */
    char display[IDE_REPORT_LIMIT];        /* Symbolized or raw section plus optional limit marker. */
    size_t raw_size;                       /* Readable bytes in raw. */
    size_t display_size;                   /* Displayed UTF-8 bytes before the section separator. */
} ReportText;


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


/* EN: Finalize shown bytes already in text->display, or copy its raw bytes.
 * The same UTF-8 normalization and limit apply on both read and close.
 * RU: Подготовить shown байтов из text->display либо скопировать исходные
 * байты. Нормализация UTF-8 и ограничение одинаковы при чтении и закрытии. */
static void display_slot(ReportText *text, size_t shown)
{
    if (!shown)
    {
        shown = text->raw_size;
        memcpy(text->display, text->raw, shown);
    }
    text->display_size = shown > REPORT_SLOT_LIMIT ? REPORT_SLOT_LIMIT : shown;
    report_utf8(text->display, text->display_size);
    if (shown > REPORT_SLOT_LIMIT)
    {
        memcpy(text->display + text->display_size, truncated, sizeof(truncated) - 1U);
        text->display_size += sizeof(truncated) - 1U;
    }
}


/* EN: Read slot into caller-owned text. Return whether matching symbols were loaded.
 * RU: Прочитать запись slot в text. Вернуть признак совпавшей расшифровки. */
static int read_slot(const char *const *slot, ReportText *text)
{
    size_t shown = 0;
    text->raw_size = fvm_player_read_report_slot(slot[0], text->raw, sizeof(text->raw));
    if (text->raw_size && slot[1])
    {
        shown = fvm_player_read_report_slot(slot[1], text->display, REPORT_SLOT_LIMIT + 1U);
        if (!same_native_report(text->raw, text->raw_size, text->display, shown))
        {
            shown = 0;
        }
    }
    display_slot(text, shown);
    return shown != 0;
}


/* EN: Match an entire displayed section at a line boundary in a borrowed
 * report snapshot. A different payload in the same slot remains pending.
 * RU: Найти целую показанную секцию на границе строки в снимке отчёта.
 * Другая запись в том же файле останется непросмотренной. */
static int contains_section(const char *snapshot, size_t size, const ReportText *text)
{
    size_t offset = 0;
    while (text->display_size < size - offset)
    {
        const char *newline;
        if (snapshot[offset + text->display_size] == '\n' &&
            !memcmp(snapshot + offset, text->display, text->display_size))
        {
            return 1;
        }
        newline = (const char *)memchr(snapshot + offset, '\n', size - offset);
        if (!newline)
        {
            break;
        }
        offset = (size_t)(newline + 1 - snapshot);
    }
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
    char combined[IDE_REPORT_LIMIT], legacy[IDE_REPORT_LIMIT];
    char acknowledged[REPORT_SLOT_LIMIT + 2U];
    ReportText entry;
    FVM_Value text;
    size_t i, legacy_size, size = 0;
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
    legacy_size = fvm_player_read_report_slot(IDE_REPORT_SEEN, legacy, sizeof(legacy));
    for (i = 0; i < sizeof(report_slots) / sizeof(*report_slots); ++i)
    {
        const char *const *slot = report_slots[i];
        read_slot(slot, &entry);
        if (!entry.raw_size ||
            (fvm_player_read_report_slot(slot[2], acknowledged, entry.raw_size + 1U) == entry.raw_size &&
             !memcmp(acknowledged, entry.raw, entry.raw_size)) ||
            contains_section(legacy, legacy_size, &entry))
        {
            continue;
        }
        if (entry.display_size >= sizeof(combined) - size - 1U)
        {
            break;
        }
        memcpy(combined + size, entry.display, entry.display_size);
        size += entry.display_size;
        combined[size++] = '\n';
    }
    if (size && fvm_value_string_bytes(&text, combined, size) == FVM_OK)
    {
        return fvm_value_to_string(context, &text, out);
    }
    return FVM_OK;
}


/* EN: Acknowledge only slot revisions present in args. Migrate entries from
 * the former combined receipt before replacing it with the most recent copy.
 * RU: Отметить просмотренными только записи из args. Перенести записи из
 * прежней общей отметки перед сохранением последнего показанного текста. */
static FVM_Result dismiss_report(FVM_Context *context, FVM_Object *receiver, unsigned count,
                                const FVM_Value *args, FVM_Value *out, void *state)
{
    char legacy[IDE_REPORT_LIMIT];
    ReportText entry;
    size_t i, legacy_size, size;
    (void)context;
    (void)receiver;
    (void)state;
    fvm_value_undefined(out);
    if (count != 1 || args->type != FVM_VALUE_STRING)
    {
        return FVM_INVALID_ARGUMENT;
    }
    legacy_size = fvm_player_read_report_slot(IDE_REPORT_SEEN, legacy, sizeof(legacy));
    size = fvm_value_string_size(args);
    for (i = 0; i < sizeof(report_slots) / sizeof(*report_slots); ++i)
    {
        const char *const *slot = report_slots[i];
        const int resolved = read_slot(slot, &entry);
        int displayed;
        if (!entry.raw_size)
        {
            continue;
        }
        displayed = contains_section(args->string, size, &entry) || contains_section(legacy, legacy_size, &entry);
        /* EN: Symbolization can finish after the window displayed the raw report.
         * RU: Расшифровка может завершиться после показа исходного отчёта. */
        if (!displayed && resolved)
        {
            display_slot(&entry, 0);
            displayed = contains_section(args->string, size, &entry) || contains_section(legacy, legacy_size, &entry);
        }
        if (displayed)
        {
            ide_report_save(slot[2], entry.raw, entry.raw_size, 0);
        }
    }
    ide_report_save(IDE_REPORT_SEEN, args->string, size, 0);
    return FVM_OK;
}


/* EN: Read the local publication sequence without filesystem I/O.
 * RU: Прочитать номер публикации без файлового ввода-вывода. */
static FVM_Result report_revision(FVM_Context *context, FVM_Object *receiver, unsigned count,
    const FVM_Value *args, FVM_Value *out, void *state)
{
    (void)context;
    (void)receiver;
    (void)args;
    (void)state;
    if (count)
    {
        return FVM_INVALID_ARGUMENT;
    }
    fvm_value_number(out, fvm_player_crash_watch_revision());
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
            result = fvm_object_define_method_rooted(context, host, "crashReportRevision", report_revision, NULL, NULL);
        }
        if (result == FVM_OK)
        {
            result = fvm_object_define_method_rooted(context, host, "dismissCrashReport", dismiss_report, NULL, NULL);
        }
    }
    return result;
}
