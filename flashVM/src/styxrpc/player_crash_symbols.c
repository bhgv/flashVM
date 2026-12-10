/* Copyright (c) 2026 bhgv
 * EN: Save human-readable native frames while the crashed binary is available.
 * RU: Сохранять расшифрованные кадры, пока доступен аварийный бинарник.
 */
#ifndef _GNU_SOURCE
#define _GNU_SOURCE /* Linux file timestamps used for binary identity. */
#endif
#include "player_crash_reports.h"

#if defined(__linux__)
#include "player_native_source.h"
#include "../../../common/debug/ide_native_identity.h"
#include "../../../common/debug/ide_report.h"
#include <ctype.h>
#include <string.h>


/* EN: Store the borrowed raw row and the single ELF argument for one frame.
 * RU: Хранить ссылку на строку отчёта и аргумент ELF для одного кадра. */
typedef struct
{
    const char *row;  /* Borrowed frame start in the report. */
    char offset[19]; /* 0x, up to 16 hexadecimal digits, and NUL. */
} CrashFrame;


/* EN: Check whether the complete raw report belongs to the reaped process.
 * RU: Проверить, принадлежит ли исходный отчёт завершившемуся процессу pid. */
static int report_from_process(const char *report, const char *pid)
{
    const char *process = strstr(report, "\nProcess ");
    const size_t length = strlen(pid);
    return process && length && !strncmp(process + 9, pid, length) && process[9 + length] == '\n';
}


/* EN: Copy a checked frame offset from row to end for the matching image.
 * RU: Скопировать проверенное смещение кадра от row до end для данного образа. */
static int crash_frame_offset(const char *row, const char *end, uint64_t identity, char *offset)
{
    const char *marker = NULL;
    const char *start, *at;
    char *finish;
    size_t digits;
    if (end - row < 3 || memcmp(row, "  #", 3))
    {
        return 0;
    }
    for (at = row; at + 2 < end; ++at)
    {
        if (at[0] == ' ' && at[1] == '@')
        {
            marker = at;
        }
    }
    if (!marker || !isxdigit((unsigned char)marker[2]) ||
        strtoull(marker + 2, &finish, 16) != identity || finish > end ||
        (finish < end && *finish != ' ') || finish - (marker + 2) > 16)
    {
        return 0;
    }
    start = marker;
    while (start > row && isxdigit((unsigned char)start[-1]))
    {
        --start;
    }
    digits = (size_t)(marker - start);
    if (!digits || digits > 16 || start - row < 3 || memcmp(start - 3, "+0x", 3))
    {
        return 0;
    }
    memcpy(offset, start - 2, digits + 2);
    offset[digits + 2] = 0;
    return 1;
}


/* EN: Index the executable's raw frame rows in order. frames and addresses
 * each hold IDE_REPORT_NATIVE_FRAMES entries. Return the number admitted.
 * RU: Найти строки кадров этого бинарника по порядку. В frames и addresses
 * есть место для IDE_REPORT_NATIVE_FRAMES элементов. Вернуть число кадров. */
static size_t index_crash_frames(const char *report, uint64_t identity,
                                 CrashFrame *frames, const char **addresses)
{
    const char *row = report, *end;
    size_t count = 0;
    while (count < IDE_REPORT_NATIVE_FRAMES && (end = strchr(row, '\n')) != NULL)
    {
        if (crash_frame_offset(row, end, identity, frames[count].offset))
        {
            frames[count].row = row;
            addresses[count] = frames[count].offset;
            ++count;
        }
        row = end + 1;
    }
    return count;
}


/* EN: Emit a readable frame and its ELF offset, or retain the raw line when
 * addr2line found neither a name nor a location. Return snprintf's length.
 * RU: Записать читаемый кадр со смещением ELF. Если нет имени и координат,
 * сохранить исходную строку. Вернуть длину в формате snprintf. */
static int write_crash_frame(char *out, size_t room, const CrashFrame *frame,
                              const char *end, const char *symbol, const char *symbol_end)
{
    static const char inferred[] = " [stack candidate]";
    const size_t suffix = sizeof(inferred) - 1;
    const char *number_end = strchr(frame->row + 3, ' ');
    const char *candidate = "";
    if ((size_t)(end - frame->row) >= suffix && !memcmp(end - suffix, inferred, suffix))
    {
        candidate = inferred;
    }
    if (!number_end || number_end >= end || symbol_end == symbol || !strncmp(symbol, "?? at ??", 8))
    {
        return snprintf(out, room, "%.*s\n", (int)(end - frame->row), frame->row);
    }
    return snprintf(out, room, "  native %.*s %.*s%s (+%s)\n",
        (int)(number_end - (frame->row + 2)), frame->row + 2,
        (int)(symbol_end - symbol), symbol, candidate, frame->offset);
}


/* EN: Join one complete batch of symbols with the corresponding report rows.
 * Preserve headers and unknown frames. Zero means no complete resolved copy.
 * RU: Соединить одну полную пачку символов со строками отчёта. Сохранить
 * заголовки и неизвестные кадры. Ноль означает неполный результат. */
static size_t format_crash_symbols(char *out, size_t capacity, const char *report,
                                    const CrashFrame *frames, size_t count, const char *symbols)
{
    const char *row = report, *end;
    size_t size = 0, index = 0;
    while ((end = strchr(row, '\n')) != NULL)
    {
        int written;
        const size_t room = capacity - size;
        if (index < count && row == frames[index].row)
        {
            const char *symbol_end = strchr(symbols, '\n');
            if (!symbol_end)
            {
                return 0;
            }
            written = write_crash_frame(out + size, room, frames + index, end, symbols, symbol_end);
            symbols = symbol_end + 1;
            ++index;
        }
        else
        {
            written = snprintf(out + size, room, "%.*s\n", (int)(end - row), row);
        }
        if (written < 0 || (size_t)written >= room)
        {
            return 0;
        }
        size += (size_t)written;
        row = end + 1;
    }
    return index == count && !*row && !*symbols ? size : 0;
}
#endif


/* EN/RU: See player_crash_reports.h. / См. player_crash_reports.h. */
int fvm_player_symbolize_crash(const char *engine, const char *pid, const char *image)
{
#if defined(__linux__)
    const char *slot, *output;
    char report[IDE_REPORT_LIMIT], symbols[IDE_REPORT_LIMIT], resolved[IDE_REPORT_LIMIT];
    CrashFrame frames[IDE_REPORT_NATIVE_FRAMES];
    const char *addresses[IDE_REPORT_NATIVE_FRAMES];
    struct stat status;
    size_t size, count;
    uint64_t identity;
    if (!strcmp(engine, "disvm"))
    {
        slot = IDE_REPORT_NATIVE_DIS;
        output = IDE_REPORT_SYMBOLS_DIS;
    }
    else if (!strcmp(engine, "flashvm"))
    {
        slot = IDE_REPORT_NATIVE_FLASH;
        output = IDE_REPORT_SYMBOLS_FLASH;
    }
    else
    {
        return 2;
    }
    if (image[0] != '/' || stat(image, &status) || !S_ISREG(status.st_mode))
    {
        return 1;
    }
    size = fvm_player_read_report_slot(slot, report, sizeof(report) - 1);
    report[size] = 0;
    if (!report_from_process(report, pid))
    {
        return 1;
    }
    identity = ide_native_identity(&status);
    count = index_crash_frames(report, identity, frames, addresses);
    if (!count || !fvm_player_native_symbols(image, identity, addresses, count, 1, symbols, sizeof(symbols)))
    {
        return 1;
    }
    size = format_crash_symbols(resolved, sizeof(resolved), report, frames, count, symbols);
    if (!size)
    {
        return 1;
    }
    ide_report_save(output, resolved, size, 0);
    return 0;
#else
    (void)engine;
    (void)pid;
    (void)image;
    return 1;
#endif
}
