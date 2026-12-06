/* Copyright (c) 2026 bhgv
 * EN: Stop real AVM1 playback and inspect or advance it using paired .state fids.
 * RU: Останавливать AVM1 и просматривать либо продвигать выполнение через fid .state.
 */
#define _POSIX_C_SOURCE 200809L /* Expose the counted snprintf declaration in C89 mode. */
#include "playback_internal.h"
#include "flashvm/debug.h"
#include "flashvm/source_debug.h"
#include "../core/source_debug_view.h"
#include <limits.h>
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
} PointRows;


/* EN: Append one whole source point, independent of the current stop.
 * RU: Дописать одну целую точку исходника независимо от текущей остановки. */
static int point_row(void *state, const char *label, unsigned long line, int basename_unique)
{
    PointRows *rows = state;
    char path[PLAYBACK_DEBUG_SOURCE_MAX * 2 + 1];
    int written;
    hex_label(path, sizeof(path), label);
    if (!path[0])
    {
        rows->omitted = 1;
        return 1;
    }
    written = snprintf(rows->bytes + rows->used, rows->capacity - rows->used,
        "debug.point=%lu %d %s\n", line, basename_unique, path);
    if (written < 0 || (size_t)written >= rows->capacity - rows->used)
    {
        return 0;
    }
    rows->used += (size_t)written;
    return 1;
}


/* EN/RU: See playback_debug.h. / См. playback_debug.h. */
size_t fvm_styxrpc_debug_points(FVM_Context *context, char *bytes, size_t capacity)
{
    static const char partial[] = "debug.points.partial=1\n"; /* The set did not fit in the snapshot. */
    PointRows rows;
    int complete;
    if (capacity > PLAYBACK_DEBUG_POINTS_MAX)
    {
        capacity = PLAYBACK_DEBUG_POINTS_MAX;
    }
    if (capacity < sizeof(partial))
    {
        return 0;
    }
    rows.bytes = bytes;
    rows.capacity = capacity - sizeof(partial) + 1;
    rows.used = 0;
    rows.omitted = 0;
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
static void capture_locals(PlaybackDebug *debug, FVM_Context *context, size_t frame)
{
    static const char *const names[] = {"undefined", "null", "boolean", "number", "string", "object"};
    size_t i;
    for (i = 0; i < PLAYBACK_DEBUG_LOCALS_MAX; ++i)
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
int fvm_styxrpc_debug_capture(PlaybackDebug *debug, FVM_Context *context, const FVM_DebugBreakpoint *point)
{
    char function[PLAYBACK_DEBUG_FUNCTION_MAX + 1], source[PLAYBACK_DEBUG_FUNCTION_MAX + 1];
    char source_hex[PLAYBACK_DEBUG_SOURCE_MAX * 2 + 1], function_hex[PLAYBACK_DEBUG_FUNCTION_MAX * 2 + 1];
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
    for (i = 0; i < frames && i < PLAYBACK_DEBUG_FRAMES_MAX; ++i)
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
    for (i = 0; i < frames && i < PLAYBACK_DEBUG_FRAMES_MAX; ++i)
    {
        capture_locals(debug, context, i);
    }
    fvm_styxrpc_debug_watch(debug, context, frames);
    return 1;
}


/* EN: Keep the timeline activation alive, running only control I/O until resume or link loss.
 * RU: Удерживать активацию шкалы, обрабатывая только управление до продолжения либо обрыва. */
static FVM_Result breakpoint(FVM_Context *context, const FVM_DebugBreakpoint *point, void *data)
{
    FVM_StyxRpcPlayback *playback = data;
    PlaybackDebug *debug = &playback->debug;
    if (!debug->ticking)
    {
        return FVM_OK;
    }
    if (playback->debug_tasks)
    {
        debug->stop = fvm_styxrpc_debug_stop_id(playback->debug_tasks);
    }
    else if (debug->stop < ULONG_MAX)
    {
        ++debug->stop;
    }
    else
    {
        return FVM_UNSUPPORTED;
    }
    if (!debug->stop || !fvm_styxrpc_debug_capture(debug, context, point))
    {
        return FVM_ERROR;
    }
    debug->resume = 0;
    debug->stopped = 1;
    while (!debug->resume && styxrpc_server_step_control(debug->server))
    {
    }
    debug->stopped = 0;
    return debug->resume ? FVM_OK : FVM_ERROR;
}


/* EN: Parse a decimal prefix, returning its byte count or zero for bad syntax/overflow.
 * RU: Разобрать десятичный префикс и вернуть размер либо ноль при ошибке/переполнении. */
static size_t decimal(const char *bytes, size_t size, unsigned long *out)
{
    size_t i = 0;
    unsigned long value = 0;
    while (i < size && bytes[i] >= '0' && bytes[i] <= '9')
    {
        unsigned long digit = (unsigned long)(bytes[i] - '0');
        if (value > (ULONG_MAX - digit) / 10UL)
        {
            return 0;
        }
        value = 10UL * value + digit;
        ++i;
    }
    *out = value;
    return i;
}


/* EN: Decode one lowercase ASCII hexadecimal digit.
 * RU: Декодировать одну строчную шестнадцатеричную цифру ASCII. */
static int source_digit(char digit)
{
    if (digit >= '0' && digit <= '9')
    {
        return digit - '0';
    }
    if (digit >= 'a' && digit <= 'f')
    {
        return digit - 'a' + 10;
    }
    return -1;
}


/* EN: Compare SWD labels across host path styles without opening any file.
 * RU: Сопоставить метки SWD с разными разделителями без открытия файла. */
static char source_separator(char byte)
{
    return byte == '\\' ? '/' : byte;
}


/* EN: Ignore the VFS root marker when comparing an authored relative name.
 * RU: Игнорировать корневой разделитель VFS при сравнении относительного имени. */
static int source_equal(const char *left, size_t left_size, const char *right, size_t right_size)
{
    size_t i;
    while (left_size && source_separator(*left) == '/')
    {
        ++left;
        --left_size;
    }
    while (right_size && source_separator(*right) == '/')
    {
        ++right;
        --right_size;
    }
    if (left_size != right_size)
    {
        return 0;
    }
    for (i = 0; i < left_size; ++i)
    {
        if (source_separator(left[i]) != source_separator(right[i]))
        {
            return 0;
        }
    }
    return 1;
}


/* EN: Find the last component of a counted path using either separator.
 * RU: Найти последний компонент пути с любым из разделителей. */
static size_t source_basename(const char *name, size_t size)
{
    while (size && source_separator(name[size - 1]) != '/')
    {
        --size;
    }
    return size;
}


/* EN: Bind an exact path, or a unique basename when author and workspace roots differ.
 * RU: Связать точный путь или единственное имя при разных корнях автора и рабочего стола. */
static int source_breakpoint(FVM_Context *context, const char *bytes, size_t size, unsigned long line, int enabled)
{
    char path[PLAYBACK_DEBUG_SOURCE_MAX];
    size_t i, length, base, modules, exact_count = 0, basename_count = 0;
    unsigned long exact = 0, basename = 0;
    if (!line || size < 3 || bytes[0] != ' ' || (size - 1) % 2 ||
        (size - 1) / 2 > sizeof(path) || fvm_debug_source_count(context, &modules) != FVM_OK)
    {
        return 0;
    }
    length = (size - 1) / 2;
    for (i = 0; i < length; ++i)
    {
        int high = source_digit(bytes[2 * i + 1]);
        int low = source_digit(bytes[2 * i + 2]);
        if (high < 0 || low < 0 || (!high && !low))
        {
            return 0;
        }
        path[i] = (char)(high * 16 + low);
    }
    base = source_basename(path, length);
    if (base == length)
    {
        return 0;
    }
    for (i = 0; i < modules; ++i)
    {
        const char *name, *text;
        size_t name_size, text_size, name_base;
        unsigned long module;
        if (fvm_debug_source_at(context, i, &module, &name, &name_size, &text, &text_size) != FVM_OK)
        {
            return 0;
        }
        if (source_equal(path, length, name, name_size))
        {
            exact = module;
            ++exact_count;
        }
        name_base = source_basename(name, name_size);
        if (length - base == name_size - name_base &&
            !memcmp(path + base, name + name_base, length - base))
        {
            basename = module;
            ++basename_count;
        }
    }
    if (exact_count == 1 || (!exact_count && basename_count == 1))
    {
        unsigned long module = exact_count ? exact : basename;
        return fvm_debug_set_source_breakpoint(context, module, line, enabled) == FVM_OK;
    }
    return 0;
}


/* EN: Interpret a debugger-only command. The stop ID must match the active stop on resume.
 * RU: Обработать команду отладчика. Номер для продолжения должен совпасть с активным. */
static int debug_command(void *data, const char *bytes, size_t size)
{
    static const char *const words[] = {"break ", "clear ", "break-line ", "clear-line ",
        "continue ", "step ", "next ", "step-line ", "next-line "};
    enum { SET, CLEAR, SET_LINE, CLEAR_LINE, CONTINUE, STEP, NEXT, STEP_LINE, NEXT_LINE };
    FVM_StyxRpcPlayback *playback = data;
    PlaybackDebug *debug = &playback->debug;
    size_t verb, prefix, digits;
    unsigned long value;
    int assigned;
    char function[PLAYBACK_DEBUG_FUNCTION_MAX + 1];
    if (!debug->attached)
    {
        return 0;
    }
    if ((size == sizeof("interrupt") - 1 && !memcmp(bytes, "interrupt", size)) ||
        (size >= sizeof("interrupt-task ") && !memcmp(bytes, "interrupt-task ", sizeof("interrupt-task ") - 1)))
    {
        const unsigned long *expected = NULL;
        if (size >= sizeof("interrupt-task "))
        {
            prefix = sizeof("interrupt-task ") - 1;
            if (decimal(bytes + prefix, size - prefix, &value) != size - prefix)
            {
                return 0;
            }
            expected = &value;
        }
        assigned = fvm_styxrpc_debug_task_command(playback->debug_tasks, PLAYBACK_TASK_PAUSE, 0, expected);
        if (assigned >= 0)
        {
            return assigned;
        }
        return !debug->stopped && playback->state == PLAYBACK_RUNNING &&
            fvm_debug_step_action(playback->context) == FVM_OK;
    }
    if (size >= sizeof("task ") && !memcmp(bytes, "task ", sizeof("task ") - 1))
    {
        prefix = sizeof("task ") - 1;
        return decimal(bytes + prefix, size - prefix, &value) == size - prefix &&
            fvm_styxrpc_debug_task_select(playback->debug_tasks, value);
    }
    for (verb = 0; verb < sizeof(words) / sizeof(*words); ++verb)
    {
        prefix = strlen(words[verb]);
        if (size > prefix && !memcmp(bytes, words[verb], prefix))
        {
            break;
        }
    }
    if (verb >= sizeof(words) / sizeof(*words))
    {
        return 0;
    }
    bytes += prefix;
    size -= prefix;
    digits = decimal(bytes, size, &value);
    if (!digits)
    {
        return 0;
    }
    if (verb >= CONTINUE)
    {
        static const PlaybackTaskCommand controls[] = {PLAYBACK_TASK_RESUME, PLAYBACK_TASK_STEP,
            PLAYBACK_TASK_NEXT, PLAYBACK_TASK_IDLE, PLAYBACK_TASK_IDLE};
        if (digits != size)
        {
            return 0;
        }
        assigned = fvm_styxrpc_debug_task_command(playback->debug_tasks, controls[verb - CONTINUE], value, NULL);
        if (assigned >= 0)
        {
            return assigned;
        }
        if (!debug->stopped || debug->resume || value != debug->stop ||
            (verb == STEP && fvm_debug_step_action(playback->context) != FVM_OK) ||
            (verb == NEXT && fvm_debug_next_action(playback->context) != FVM_OK) ||
            ((verb == STEP_LINE || verb == NEXT_LINE) &&
             fvm_debug_step_source(playback->context, verb == NEXT_LINE) != FVM_OK))
        {
            return 0;
        }
        debug->resume = 1;
        return 1;
    }
    if (fvm_styxrpc_debug_task_command(playback->debug_tasks, PLAYBACK_TASK_IDLE, 0, NULL) >= 0)
    {
        return 0;
    }
    size -= digits;
    bytes += digits;
    if (verb == SET_LINE || verb == CLEAR_LINE)
    {
        return source_breakpoint(playback->context, bytes, size, value, verb == SET_LINE);
    }
    if (size)
    {
        if (*bytes != ' ' || size < 2 || size > sizeof(function) ||
            memchr(bytes + 1, 0, size - 1) || memchr(bytes + 1, '\n', size - 1))
        {
            return 0;
        }
        memcpy(function, bytes + 1, size - 1);
        --size;
    }
    function[size] = 0;
    return fvm_debug_set_breakpoint(playback->context, function, value, verb == SET) == FVM_OK;
}


/* EN/RU: See playback_debug.h. / См. playback_debug.h. */
void fvm_styxrpc_debug_init(FVM_StyxRpcPlayback *playback, StyxRpcServer *server)
{
    playback->debug.server = server;
    if (server)
    {
        if (!playback->debug_tasks)
        {
            playback->debug_tasks = fvm_styxrpc_debug_tasks_create();
        }
        styxrpc_control_set_extension(playback->control, debug_command);
    }
}


/* EN/RU: See playback_debug.h. / См. playback_debug.h. */
FVM_Result fvm_styxrpc_debug_attach(FVM_StyxRpcPlayback *playback)
{
    PlaybackDebug *debug = &playback->debug;
    FVM_Result result;
    if (!debug->server || debug->attached)
    {
        return FVM_OK;
    }
    result = fvm_debug_set_breakpoint_handler(playback->context, breakpoint, playback);
    debug->attached = result == FVM_OK;
    return result;
}


/* EN/RU: See playback_debug.h. / См. playback_debug.h. */
size_t fvm_styxrpc_debug_sample(const PlaybackDebug *debug, char *bytes, size_t capacity)
{
    static const char armed[] = "debug.state=armed\n";
    static const char partial[] = "debug.watch.partial=1\n"; /* Mark a shortened stopped snapshot. */
    size_t length;
    if (!debug->attached)
    {
        return 0;
    }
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
