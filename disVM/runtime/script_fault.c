/* Copyright (c) 2026 bhgv
 * EN: Capture a script traceback while the faulting owner's frames are live.
 * RU: Захват стека скрипта, пока кадры сбойной задачи доступны.
 */
#include "lib9.h"
#include "interp.h"
#include "script.h"
#include "sblmap.h"
#include "diagnostics/location.h"
#include <limits.h>
#include <stdarg.h>
#include <stdio.h>

static __thread DvmScriptError pending; /* Owner's native copy until handler search completes. */
static __thread int captured;           /* One crossing per completed handler search. */

/* EN: Write borrowed bytes to this owner's inherited stderr.
 * RU: Записать заимствованные байты в унаследованный stderr этой задачи. */
void dvm_script_stderr(const char *text, size_t size);


/* EN: Append one bounded formatted frame to the native report.
 * RU: Добавить форматированный кадр в нативный отчёт с ограничением длины. */
static void trace(DvmScriptError *report, const char *format, ...)
{
    size_t used = strlen(report->trace);
    va_list args;
    va_start(args, format);
    vsnprintf(report->trace + used, sizeof(report->trace) - used, format, args);
    va_end(args);
}


/* [GC:] EN: Resolve one borrowed live frame through its own immutable history.
 * The native frame path is used for library fallback, never for a .bs offset.
 * RU: Разрешить живой заимствованный кадр по неизменяемым символам.
 * Нативный путь используется для библиотечных кадров без смещений .bs. */
static void frame_location(DvmScriptError *report, Modlink *link, const void *next)
{
    DVM_DiagnosticLocation position;
    dvm_diagnostic_location_copy(&position, link, next);
    int pc = position.next_pc > 0 ? position.next_pc - 1 : 0;
    SblMap *symbols = link->m->script_symbols;
    SblEntry entry;
    if (symbols && (position.flags & DVM_LOCATION_VALID) && sblmap_entry(symbols, pc, &entry) == SBL_OK)
    {
        const char *path = sblmap_file(symbols, entry.start_file);
        const char *leaf = path ? strrchr(path, '/') : NULL;
        if (path && entry.start_line && entry.start_line <= INT_MAX &&
            strcmp(leaf ? leaf + 1 : path, "__limbo_script_generated"))
        {
            int column = entry.start_column < INT_MAX ? (int)entry.start_column : 0;
            if (!report->line)
            {
                snprintf(report->path, sizeof(report->path), "%s", path);
                report->line = (int)entry.start_line;
                report->column = column;
                if (entry.stop_file == entry.start_file && entry.stop_line == entry.start_line &&
                    entry.stop_column > entry.start_column && entry.stop_column <= INT_MAX)
                {
                    report->end_column = (int)entry.stop_column;
                }
            }
            const char *function = sblmap_function(symbols, pc);
            if (function && !strcmp(function, "__limbo_script_entry"))
            {
                function = "<script>";
            }
            trace(report, "  at %s:%lu:%d%s%s (pc %d)\n", path, (unsigned long)entry.start_line,
                  column + 1, function ? " in " : "", function ? function : "", pc);
        }
    }
    else if (position.flags & DVM_LOCATION_VALID)
    {
        trace(report, "  at %s (pc %d)\n", position.path[0] ? position.path : position.name, pc);
    }
}


/* EN/RU: See script.h. / См. script.h. */
void dvm_script_capture(const char *error, const void *target)
{
    captured = 0;
    if (!*error)
    {
        return;
    }
    const void *fp = DVM_R.FP;
    Modlink *link = DVM_R.M;
    Module *script = NULL;
    unsigned visited = 0;
    while (fp && fp != target && visited++ < 4096 && link && link != H && link->m && link->m != H)
    {
        if (!script && link->m->script_symbols)
        {
            script = link->m;
        }
        Frame frame;
        memcpy(&frame, fp, sizeof(frame));
        fp = frame.fp;
        if (frame.mr)
        {
            link = frame.mr;
        }
    }
    if (!script || (target && fp == target && link && link != H && link->m && link->m->script_symbols))
    {
        return;
    }
    memset(&pending, 0, sizeof(pending));
    pending.offset = -1;
    pending.column = -1;
    pending.end_column = -1;
    snprintf(pending.note, sizeof(pending.note), "%s", error);
    snprintf(pending.path, sizeof(pending.path), "%s", script->path);
    trace(&pending, "Limbo script: %s\nBacktrace:\n", error);
    fp = DVM_R.FP;
    link = DVM_R.M;
    const void *pc = DVM_R.PC;
    unsigned shown = 0;
    int in_script = 0;
    while (fp && fp != target && shown < 24 && link && link != H && link->m && link->m != H)
    {
        in_script |= link->m == script;
        frame_location(&pending, link, pc);
        ++shown;
        Frame frame;
        memcpy(&frame, fp, sizeof(frame));
        fp = frame.fp;
        pc = frame.lr;
        if (frame.mr)
        {
            link = frame.mr;
            if (in_script && link != H && link->m && !link->m->script_symbols)
            {
                if (fp != target)
                {
                    trace(&pending, "  from %s\n", link->m->path);
                }
                break;
            }
        }
    }
    if (shown == 24)
    {
        trace(&pending, "  ...\n");
    }
    captured = 1;
}


/* EN/RU: See script.h. / См. script.h. */
int dvm_script_report(void)
{
    if (!captured)
    {
        return 0;
    }
    captured = 0;
    dvm_script_publish(&pending);
    dvm_script_stderr(pending.trace, strlen(pending.trace));
    return 1;
}
