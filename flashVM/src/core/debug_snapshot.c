/* Copyright (c) 2026 bhgv
 * EN: Copy bounded stop and source-point snapshots on the AVM1 owner.
 * RU: Копировать ограниченные снимки остановок и точек у владельца AVM1.
 */
#if !defined(_WIN32) && !defined(_POSIX_C_SOURCE)
#define _POSIX_C_SOURCE 200809L /* Declare snprintf in C89 builds on POSIX. */
#endif
#include "debug_snapshot.h"
#include "flashvm/source_debug.h"
#include "source_debug_view.h"
#include "../../../common/debug/abc_source.h"
#include <stdio.h>
#include <string.h>


/* EN: Copy a counted label into a .state line without admitting controls or raw newlines.
 * RU: Скопировать подпись с длиной в строку .state без управляющих символов и переводов. */
static void copy_label(char *to, size_t capacity, const char *from, size_t size)
{
    size_t i;
    if (size >= capacity)
    {
        size = capacity - 1;
    }
    for (i = 0; i < size; ++i)
    {
        unsigned char byte = (unsigned char)from[i];
        to[i] = byte >= ' ' && byte < 127 ? (char)byte : '?';
    }
    to[size] = 0;
}


/* EN: Encode a whole bounded UTF-8 label for the IDE, independent of display text.
 * RU: Закодировать полную ограниченную подпись UTF-8 для IDE отдельно от отображения. */
static void hex_label(char *to, size_t capacity, const char *from)
{
    static const char digits[] = "0123456789abcdef";
    size_t i;
    size_t length = strlen(from);
    if (length > (capacity - 1) / 2)
    {
        length = 0;
    }
    for (i = 0; i < length; ++i)
    {
        unsigned char byte = (unsigned char)from[i];
        to[2 * i] = digits[byte >> 4];
        to[2 * i + 1] = digits[byte & 15];
    }
    to[2 * i] = 0;
}


/* Borrowed output for the enabled source-point visitor. */
typedef struct PointRows
{
    char *bytes;     /* Destination within the current .state sample. */
    size_t capacity; /* Remaining capacity, excluding the partial notice. */
    size_t used;     /* Complete rows copied so far. */
    int omitted;    /* A label exceeded the protocol's source-path limit. */
    const char *abc_entry; /* Optional authored path for the native ABC entry. */
} PointRows;


/* EN: Append one whole source point, independent of the current stop.
 * RU: Дописать одну целую точку исходника независимо от текущей остановки. */
static int point_row(void *state, const char *label, unsigned long line, int basename_unique, const char *expression)
{
    PointRows *rows = state;
    char path[FVM_DEBUG_SOURCE_MAX * 2 + 1];
    char condition[FVM_DEBUG_CONDITION_MAX * 2 + 1];
    const char *suffix = "";
    int written;
    condition[0] = 0;
    if (expression)
    {
        hex_label(condition, sizeof(condition), expression);
        suffix = " ";
    }
    if (rows->abc_entry && !strcmp(label, FVM_ABC_IDE_SOURCE))
    {
        label = rows->abc_entry;
    }
    hex_label(path, sizeof(path), label);
    if (!path[0])
    {
        rows->omitted = 1;
        return 1;
    }
    written = snprintf(rows->bytes + rows->used, rows->capacity - rows->used,
        "debug.point=%lu %d %s%s%s\n", line, basename_unique, path, suffix, condition);
    if (written < 0 || (size_t)written >= rows->capacity - rows->used)
    {
        return 0;
    }
    rows->used += (size_t)written;
    return 1;
}


/* EN/RU: See debug_snapshot.h. / См. debug_snapshot.h. */
size_t fvm_debug_snapshot_points(FVM_Context *context, const char *abc_entry, char *bytes, size_t capacity)
{
    static const char partial[] = "debug.points.partial=1\n"; /* The set did not fit in the snapshot. */
    PointRows rows;
    int complete;
    if (capacity > FVM_DEBUG_POINTS_MAX)
    {
        capacity = FVM_DEBUG_POINTS_MAX;
    }
    if (capacity < sizeof(partial))
    {
        return 0;
    }
    rows.bytes = bytes;
    rows.capacity = capacity - sizeof(partial) + 1;
    rows.used = 0;
    rows.omitted = 0;
    rows.abc_entry = abc_entry;
    complete = fvm_debug_visit_source_points(context, point_row, &rows);
    if (!complete || rows.omitted)
    {
        memcpy(bytes + rows.used, partial, sizeof(partial) - 1);
        rows.used += sizeof(partial) - 1;
    }
    return rows.used;
}


/* EN: Copy one stopped frame's raw local values. No conversion runs guest code.
 * RU: Скопировать исходные локальные значения кадра без вызовов программы. */
static void capture_locals(FVM_DebugSnapshot *debug, FVM_Context *context, size_t frame)
{
    static const char *const names[] = {"undefined", "null", "boolean", "number", "string", "object"};
    size_t i;
    for (i = 0; i < FVM_DEBUG_LOCALS_MAX; ++i)
    {
        const char *name;
        size_t length, available;
        char label[48], text[56];
        FVM_Value value;
        int extent;
        if (fvm_crash_local(context, frame, i, &name, &length, &value) != FVM_OK)
        {
            break;
        }
        copy_label(label, sizeof(label), name, length);
        if (value.type == FVM_VALUE_NUMBER)
        {
            snprintf(text, sizeof(text), "%.17g", value.number);
        }
        else if (value.type == FVM_VALUE_STRING)
        {
            copy_label(text, sizeof(text), value.string, fvm_value_string_size(&value));
        }
        else if (value.type == FVM_VALUE_BOOLEAN)
        {
            strcpy(text, value.boolean ? "true" : "false");
        }
        else
        {
            text[0] = 0;
        }
        available = sizeof(debug->snapshot) - debug->length;
        extent = snprintf(debug->snapshot + debug->length, available, "debug.local.%lu.%lu=%s %s %s\n",
            (unsigned long)frame, (unsigned long)i, label, names[value.type], text);
        if (extent < 0 || (size_t)extent >= available)
        {
            break;
        }
        debug->length += (size_t)extent;
    }
}


/* EN: Format the live AVM1 location and bounded innermost frames into the owner's buffer.
 * RU: Записать текущую позицию AVM1 и ограниченный внутренний стек в буфер владельца. */
int fvm_debug_capture_snapshot(FVM_DebugSnapshot *debug, FVM_Context *context, const FVM_DebugBreakpoint *point,
    FVM_DebugWatchIndex *index)
{
    char function[FVM_DEBUG_FUNCTION_MAX + 1], source[FVM_DEBUG_FUNCTION_MAX + 1];
    char source_hex[FVM_DEBUG_SOURCE_MAX * 2 + 1], function_hex[FVM_DEBUG_FUNCTION_MAX * 2 + 1];
    size_t frames, i;
    int count;
    if (fvm_debug_frame_count(context, &frames) != FVM_OK)
    {
        return 0;
    }
    copy_label(function, sizeof(function), point->function, strlen(point->function));
    copy_label(source, sizeof(source), point->source, strlen(point->source));
    count = snprintf(debug->snapshot, sizeof(debug->snapshot),
        "debug.state=stopped\ndebug.stop=%lu\ndebug.offset=%lu\ndebug.line=%lu\ndebug.function=%s\n"
        "debug.source=%s\ndebug.frames=%lu\n",
        debug->stop, point->offset, point->line, function, source, (unsigned long)frames);
    if (count < 0 || (size_t)count >= sizeof(debug->snapshot))
    {
        return 0;
    }
    debug->length = (size_t)count;
    if (point->line && point->source[0])
    {
        size_t available = sizeof(debug->snapshot) - debug->length;
        hex_label(source_hex, sizeof(source_hex), point->source);
        hex_label(function_hex, sizeof(function_hex), point->function);
        if (source_hex[0])
        {
            count = snprintf(debug->snapshot + debug->length, available,
                "debug.source.hex=%s\ndebug.function.hex=%s\n", source_hex, function_hex);
            if (count >= 0 && (size_t)count < available)
            {
                debug->length += (size_t)count;
            }
        }
    }
    for (i = 0; i < frames && i < FVM_DEBUG_FRAMES_MAX; ++i)
    {
        FVM_DebugFrame frame;
        size_t capacity = sizeof(debug->snapshot) - debug->length;
        if (fvm_debug_frame_at(context, i, &frame) != FVM_OK)
        {
            return 0;
        }
        copy_label(function, sizeof(function), frame.function, frame.function_size);
        count = snprintf(debug->snapshot + debug->length, capacity, "debug.frame.%lu=%lu %d %s\n",
            (unsigned long)i, frame.offset, (int)frame.engine, function);
        if (count < 0 || (size_t)count >= capacity)
        {
            return 0;
        }
        debug->length += (size_t)count;
    }
    for (i = 0; i < frames && i < FVM_DEBUG_FRAMES_MAX; ++i)
    {
        capture_locals(debug, context, i);
    }
    fvm_debug_capture_watch(debug, context, frames, index);
    return 1;
}


/* EN/RU: See debug_snapshot.h. / См. debug_snapshot.h. */
size_t fvm_debug_snapshot_text(const FVM_DebugSnapshot *debug, char *bytes, size_t capacity)
{
    static const char armed[] = "debug.state=armed\n";
    static const char partial[] = "debug.watch.partial=1\n"; /* Mark a shortened stopped snapshot. */
    size_t length;
    length = debug->stopped ? debug->length : sizeof(armed) - 1;
    if (length <= capacity)
    {
        memcpy(bytes, debug->stopped ? debug->snapshot : armed, length);
        return length;
    }
    if (debug->stopped && capacity >= sizeof(partial))
    {
        length = capacity - sizeof(partial) + 1;
        while (length && debug->snapshot[length - 1] != '\n')
        {
            --length;
        }
        if (length)
        {
            memcpy(bytes, debug->snapshot, length);
            memcpy(bytes + length, partial, sizeof(partial) - 1);
            return length + sizeof(partial) - 1;
        }
    }
    return 0;
}
