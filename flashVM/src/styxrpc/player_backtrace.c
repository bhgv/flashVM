/* Copyright (c) 2026 bhgv
 * EN: Format copied ActionScript failures from the player and its detached workers.
 * RU: Печатать снимки ошибок ActionScript из плеера и его отделённых задач.
 */
#define _POSIX_C_SOURCE 200809L /* Serialize each stream backtrace across player threads. */
#include "player_backtrace.h"
#include "../core/crash_report.h"
#include "../../../common/debug/ide_report.h"
#include "flashvm/crash.h"
#include "flashvm/exception.h"
#include <stdio.h>
#include <string.h>

#define PLAYER_TRACE_TEXT 512U /* Limit a borrowed text field in a diagnostic. */
#define PLAYER_TRACE_FRAMES 32U /* Limit the terminal report, independently of retained data. */


/* EN: Print bounded text borrowed from the VM without evaluating AS properties.
 * RU: Напечатать ограниченную строку VM без вычисления свойств AS. */
static void fault_text(FILE *stream, const char *text, size_t size)
{
    size_t i;
    for (i = 0; i < size && i < PLAYER_TRACE_TEXT; ++i)
    {
        const unsigned char value = (unsigned char)text[i];
        fputc(value >= 32 && value != 127 ? value : ' ', stream);
    }
    if (i < size)
    {
        fputs("…", stream);
    }
}


/* EN: Name the status without invoking conversions in the failing context.
 * RU: Дать имя статусу без преобразований в ошибочном контексте. */
static const char *fault_status(FVM_Result result)
{
    switch (result)
    {
    case FVM_INVALID_ARGUMENT:
        return "invalid argument";
    case FVM_NOT_FOUND:
        return "entry not found";
    case FVM_OUT_OF_MEMORY:
        return "out of memory";
    case FVM_UNSUPPORTED:
        return "unsupported operation";
    case FVM_EXCEPTION:
        return "exception";
    default:
        return "execution failed";
    }
}


/* EN/RU: See player_backtrace.h. / См. player_backtrace.h. */
void fvm_styxrpc_player_backtrace(FVM_Context *context, unsigned long worker, const char *entry)
{
    size_t count, i;
    FVM_Result result, diagnostic;
    FVM_ExceptionInfo info;
    FVM_Value thrown;
    FILE *stream = stderr;
    char *text = NULL;
    size_t size = 0;
    if (fvm_crash_info(context, &count, &result, &diagnostic) != FVM_OK)
    {
        return;
    }
    if (getenv(IDE_REPORT_DIR))
    {
        FILE *buffer = open_memstream(&text, &size);
        if (buffer)
        {
            stream = buffer;
        }
    }
    flockfile(stream);
    fputs("FlashVM: uncaught ActionScript error", stream);
    if (worker)
    {
        fprintf(stream, " in asinc worker #%lu", worker);
    }
    fprintf(stream, " (%s, status %d)", fault_status(result), (int)result);
    if (fvm_exception_info(context, &info) == FVM_OK && info.message[0])
    {
        fputs(": ", stream);
        fault_text(stream, info.message, strlen(info.message));
    }
    else if (fvm_exception_get(context, &thrown) == FVM_OK && thrown.type == FVM_VALUE_STRING)
    {
        fputs(": ", stream);
        fault_text(stream, thrown.string, fvm_value_string_size(&thrown));
    }
    fputs("\nBacktrace:\n", stream);
    for (i = 0; i < count && i < PLAYER_TRACE_FRAMES; ++i)
    {
        FVM_CrashFrame frame;
        FVM_CrashEngine engine = FVM_CRASH_ENGINE_INTERPRETER;
        const char *mode;
        if (fvm_crash_frame(context, i, &frame) != FVM_OK)
        {
            break;
        }
        fputs("  at ", stream);
        if (entry && *entry && i + 1 == count && !strcmp(frame.function, "<function>"))
        {
            fault_text(stream, entry, strlen(entry));
        }
        else
        {
            fault_text(stream, frame.function, frame.function_size);
        }
        if (frame.source_size)
        {
            fputs(" in ", stream);
            fault_text(stream, frame.source, frame.source_size);
            if (frame.line)
            {
                fprintf(stream, ":%lu", frame.line);
            }
        }
        fvm_crash_frame_engine(context, i, &engine);
        mode = engine == FVM_CRASH_ENGINE_JIT ? "JIT" :
            engine == FVM_CRASH_ENGINE_NATIVE ? "native attachment" : "interpreted";
        fprintf(stream, " (AVM%s +%lu, %s)\n",
            fvm_crash_frame_is_avm2(context, i) ? "2" : "1", frame.offset, mode);
    }
    if (i < count)
    {
        fputs("  ...\n", stream);
    }
    fflush(stream);
    funlockfile(stream);
    if (stream != stderr)
    {
        if (!fclose(stream) && text)
        {
            ide_report_save(worker ? IDE_REPORT_FLASH_WORKER : IDE_REPORT_FLASH, text, size, 1);
            flockfile(stderr);
            fwrite(text, 1, size, stderr);
            fflush(stderr);
            funlockfile(stderr);
        }
        free(text);
    }
    fvm_crash_clear(context);
}
