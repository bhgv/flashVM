/* Copyright (c) 2026 bhgv
 * EN: Stop real AVM1 playback and inspect or advance it using paired .state fids.
 * RU: Останавливать AVM1 и просматривать либо продвигать выполнение через fid .state.
 */
#define _POSIX_C_SOURCE 200809L /* Expose the counted snprintf declaration in C89 mode. */
#include "playback_internal.h"
#include "flashvm/debug.h"
#include "flashvm/source_debug.h"
#include "../core/source_debug_view.h"
#include "../core/source_debug_constants.h"
#include <limits.h>
#include <stdio.h>
#include <string.h>


/* EN: Keep the timeline activation alive, running only control I/O until resume or link loss.
 * RU: Удерживать активацию шкалы, обрабатывая только управление до продолжения либо обрыва. */
static FVM_Result breakpoint(FVM_Context *context, const FVM_DebugBreakpoint *point, void *data)
{
    FVM_StyxRpcPlayback *playback = data;
    PlaybackDebug *debug = &playback->debug;
    FVM_DebugWatchIndex index;
    if (!debug->ticking)
    {
        return FVM_OK;
    }
    debug->pause_pending = 0;
    if (debug->enter_source)
    {
        debug->enter_source = 0;
        if (!point->line && fvm_debug_step_source(context, 0) == FVM_OK)
        {
            return FVM_OK;
        }
    }
    if (playback->debug_tasks)
    {
        debug->sample.stop = fvm_debug_stop_id(playback->debug_tasks);
    }
    else if (debug->sample.stop < ULONG_MAX)
    {
        ++debug->sample.stop;
    }
    else
    {
        return FVM_UNSUPPORTED;
    }
    if (!debug->sample.stop || !fvm_debug_capture_snapshot(&debug->sample, context, point, &index))
    {
        return FVM_ERROR;
    }
    if (debug->scene_supported)
    {
        fvm_attached_scene_stop(&debug->scene, context, playback->root);
    }
    debug->resume = 0;
    debug->watch_index = &index;
    debug->sample.stopped = 1;
    while (!debug->resume && styxrpc_server_step_control(debug->server))
    {
    }
    debug->sample.stopped = 0;
    debug->watch_index = NULL;
    fvm_debug_watch_release(&index);
    return debug->resume > 0 ? FVM_OK : FVM_ERROR;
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
static int source_breakpoint(FVM_Context *context, const char *bytes, size_t size, unsigned long line, int enabled,
    const char *expression, size_t expression_size)
{
    char path[FVM_DEBUG_SOURCE_MAX];
    size_t i, length, base, modules, exact_count = 0, basename_count = 0;
    const size_t prefix = sizeof(FVM_SWD_QUALIFIED_PREFIX) - 1;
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
        if ((name_size < prefix || memcmp(name, FVM_SWD_QUALIFIED_PREFIX, prefix)) &&
            length - base == name_size - name_base &&
            !memcmp(path + base, name + name_base, length - base))
        {
            basename = module;
            ++basename_count;
        }
    }
    if (exact_count == 1 || (!exact_count && basename_count == 1))
    {
        unsigned long module = exact_count ? exact : basename;
        return (expression ? fvm_debug_set_source_condition(context, module, line, expression,
            expression_size) : fvm_debug_set_source_breakpoint(context, module, line, enabled)) == FVM_OK;
    }
    return 0;
}


/* EN: Decode the condition separately so authored source labels remain unchanged.
 * RU: Декодировать условие отдельно от исходного имени скрипта. */
static int conditional_point(FVM_Context *context, const char *bytes, size_t size, unsigned long line)
{
    char expression[FVM_DEBUG_CONDITION_MAX];
    const char *separator = size > 1 ? memchr(bytes + 1, ' ', size - 1) : NULL;
    size_t i, length;
    if (!separator)
    {
        return 0;
    }
    length = size - (size_t)(separator + 1 - bytes);
    if (!length || (length & 1U) || length / 2 > sizeof(expression))
    {
        return 0;
    }
    for (i = 0; i < length; i += 2)
    {
        int high = source_digit(separator[i + 1]);
        int low = source_digit(separator[i + 2]);
        if (high < 0 || low < 0)
        {
            return 0;
        }
        expression[i / 2] = (char)(high * 16 + low);
    }
    return source_breakpoint(context, bytes, (size_t)(separator - bytes), line, 1, expression, length / 2);
}


/* EN: Interpret a debugger-only command. The stop ID must match the active stop on resume.
 * RU: Обработать команду отладчика. Номер для продолжения должен совпасть с активным. */
static int debug_command(void *data, const char *bytes, size_t size)
{
    static const char *const words[] = {"break ", "clear ", "break-line ", "clear-line ", "break-line-if ",
        "continue ", "step ", "next ", "step-line ", "next-line ", "finish ", "finish-line "};
    enum { SET, CLEAR, SET_LINE, CLEAR_LINE, SET_IF, CONTINUE, STEP, NEXT, STEP_LINE, NEXT_LINE, FINISH, FINISH_LINE };
    FVM_StyxRpcPlayback *playback = data;
    PlaybackDebug *debug = &playback->debug;
    size_t verb, prefix, digits;
    unsigned long value;
    int assigned;
    char function[FVM_DEBUG_FUNCTION_MAX + 1];
    if (!debug->attached)
    {
        return 0;
    }
    if (size == sizeof("pause-all") - 1 && !memcmp(bytes, "pause-all", size))
    {
        return fvm_styxrpc_debug_group(playback, 1);
    }
    if (size == sizeof("continue-all") - 1 && !memcmp(bytes, "continue-all", size))
    {
        return fvm_styxrpc_debug_group(playback, 0);
    }
    if (size > sizeof("reload-") - 1 && !memcmp(bytes, "reload-", sizeof("reload-") - 1))
    {
        return fvm_styxrpc_reload_command(playback, bytes, size, 0);
    }
    if (size > sizeof("symbols-") - 1 && !memcmp(bytes, "symbols-", sizeof("symbols-") - 1))
    {
        return fvm_styxrpc_reload_command(playback, bytes, size, 1);
    }
    if (size >= sizeof("watch-page ") && !memcmp(bytes, "watch-page ", sizeof("watch-page ") - 1))
    {
        return fvm_styxrpc_watch_command(playback, bytes + sizeof("watch-page ") - 1,
            size - (sizeof("watch-page ") - 1));
    }
    if (size == sizeof("arm-step") - 1 && !memcmp(bytes, "arm-step", size))
    {
        return !debug->sample.stopped && playback->state == PLAYBACK_DEBUG &&
            fvm_debug_step_action(playback->context) == FVM_OK;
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
        assigned = fvm_debug_task_command(playback->debug_tasks, FVM_DEBUG_TASK_PAUSE, 0, expected);
        if (assigned >= 0)
        {
            return assigned;
        }
        debug->pause_pending = !debug->sample.stopped && playback->state == PLAYBACK_RUNNING &&
            fvm_debug_step_action(playback->context) == FVM_OK;
        return debug->pause_pending;
    }
    if (size >= sizeof("task ") && !memcmp(bytes, "task ", sizeof("task ") - 1))
    {
        prefix = sizeof("task ") - 1;
        return decimal(bytes + prefix, size - prefix, &value) == size - prefix &&
            fvm_debug_task_select(playback->debug_tasks, value);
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
        static const FVM_DebugTaskCommand controls[] = {FVM_DEBUG_TASK_RESUME, FVM_DEBUG_TASK_STEP,
            FVM_DEBUG_TASK_NEXT, FVM_DEBUG_TASK_SOURCE_STEP, FVM_DEBUG_TASK_SOURCE_NEXT,
            FVM_DEBUG_TASK_FINISH, FVM_DEBUG_TASK_SOURCE_FINISH};
        if (digits != size)
        {
            return 0;
        }
        assigned = fvm_debug_task_command(playback->debug_tasks, controls[verb - CONTINUE], value, NULL);
        if (assigned >= 0)
        {
            return assigned;
        }
        if (!debug->sample.stopped || debug->resume || value != debug->sample.stop ||
            (verb == STEP && fvm_debug_step_action(playback->context) != FVM_OK) ||
            (verb == NEXT && fvm_debug_next_action(playback->context) != FVM_OK) ||
            ((verb == STEP_LINE || verb == NEXT_LINE) &&
             fvm_debug_step_source(playback->context, verb == NEXT_LINE) != FVM_OK))
        {
            return 0;
        }
        if (verb == FINISH || verb == FINISH_LINE)
        {
            FVM_Result result = fvm_debug_finish_action(playback->context);
            if (result != FVM_OK && result != FVM_NOT_FOUND)
            {
                return 0;
            }
            debug->enter_source = result == FVM_OK && verb == FINISH_LINE;
        }
        debug->resume = 1;
        return 1;
    }
    size -= digits;
    bytes += digits;
    if (verb == SET_LINE || verb == CLEAR_LINE)
    {
        return source_breakpoint(playback->context, bytes, size, value, verb == SET_LINE, NULL, 0);
    }
    if (verb == SET_IF)
    {
        return conditional_point(playback->context, bytes, size, value);
    }
    if (fvm_debug_task_command(playback->debug_tasks, FVM_DEBUG_TASK_IDLE, 0, NULL) >= 0)
    {
        return 0;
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


#ifdef STYXRPC_CONTROL_MOVIE_SNAPSHOT
/* EN: Match the handed-off image and stop before accepting an exact viewport command.
 * RU: Сверить образ и остановку перед приёмом точной команды просмотра. */
static int movie_command(void *data, const char *bytes, size_t size)
{
    FVM_StyxRpcPlayback *playback = data;
    const PlaybackDebug *debug = &playback->debug;
    unsigned long value;
    size_t prefix, digits;
    if (size && bytes[size - 1] == '\n')
    {
        --size;
    }
    prefix = sizeof("scene ") - 1;
    if (!debug->attached || size <= prefix || memcmp(bytes, "scene ", prefix))
    {
        return 0;
    }
    digits = decimal(bytes + prefix, size - prefix, &value);
    if (!digits || value != playback->scene_epoch || prefix + digits >= size || bytes[prefix + digits] != ' ')
    {
        return 0;
    }
    prefix += digits + 1;
    digits = decimal(bytes + prefix, size - prefix, &value);
    return digits && value == (debug->sample.stopped ? debug->sample.stop : 0) &&
        prefix + digits < size && bytes[prefix + digits] == ' ' && fvm_attached_scene_command(debug->scene,
            bytes + prefix + digits + 1, size - prefix - digits - 1, debug->sample.stopped);
}


/* EN: Expose one counted detached movie and the exact timeline stop.
 * RU: Передать снимок ролика с длиной и точным номером остановки шкалы. */
static int movie_snapshot(void *data, unsigned char **out, size_t *length)
{
    FVM_StyxRpcPlayback *playback = data;
    const PlaybackDebug *debug = &playback->debug;
    return fvm_attached_scene_snapshot(debug->scene, playback->scene_epoch,
        debug->sample.stopped ? debug->sample.stop : 0, out, length);
}


#endif


/* EN/RU: See playback_debug.h. / См. playback_debug.h. */
void fvm_styxrpc_debug_init(FVM_StyxRpcPlayback *playback, StyxRpcServer *server)
{
    playback->debug.server = server;
    if (server)
    {
        if (!playback->debug_tasks)
        {
            playback->debug_tasks = fvm_debug_tasks_create();
        }
        styxrpc_control_set_extension(playback->control, debug_command);
#ifdef STYXRPC_CONTROL_MOVIE_SNAPSHOT
        styxrpc_control_set_movie(playback->control, movie_snapshot, movie_command);
        playback->debug.scene_supported = 1;
#endif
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
    if (!debug->attached)
    {
        return 0;
    }
    return fvm_debug_snapshot_text(&debug->sample, bytes, capacity);
}
