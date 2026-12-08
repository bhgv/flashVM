/* Copyright (c) 2026 bhgv
 * EN: Stage a counted SWF/SWD replacement while the old debugger stop is retained.
 * RU: Подготовить согласованные SWF и SWD, удерживая прежнюю остановку.
 */
#include "playback_internal.h"
#include "../core/source_debug_view.h"
#include <limits.h>
#include <stdlib.h>
#include <string.h>


/* EN: Consume a bounded decimal field and its optional following separator.
 * RU: Прочитать ограниченное десятичное поле и следующий разделитель, если он есть. */
static int number(const char **at, size_t *left, unsigned long *value)
{
    size_t digits = 0;
    *value = 0;
    while (*left && **at >= '0' && **at <= '9')
    {
        unsigned long digit = (unsigned long)(**at - '0');
        if (*value > (ULONG_MAX - digit) / 10UL)
        {
            return 0;
        }
        *value = *value * 10UL + digit;
        ++*at;
        --*left;
        ++digits;
    }
    if (*left)
    {
        if (**at != ' ')
        {
            return 0;
        }
        ++*at;
        --*left;
    }
    return digits != 0;
}


/* EN: Read one hex digit from a checked upload fragment.
 * RU: Прочитать одну цифру из фрагмента загрузки. */
static int hex(char byte)
{
    if (byte >= '0' && byte <= '9')
    {
        return byte - '0';
    }
    return byte >= 'a' && byte <= 'f' ? byte - 'a' + 10 : -1;
}


/* EN: Decode the replacement and validate all sidecars together in a fresh context.
 * RU: Разобрать замену и проверить все файлы символов вместе в новом контексте. */
static int validate(FVM_StyxRpcPlayback *playback)
{
    FVM_PlaybackProject *project = malloc(sizeof(*project));
    FVM_Context *context = NULL;
    FVM_Result result;
    if (!project || !fvm_playback_project_decode(project, playback->reload_bytes, playback->reload_length) ||
        (project->count && !playback->spec.session))
    {
        free(project);
        return 0;
    }
    result = fvm_context_create(playback->spec.runtime, &context);
    if (result == FVM_OK)
    {
        result = fvm_load_memory(context, project->root.swf, project->root.swf_size);
        if (result == FVM_OK)
        {
            result = fvm_playback_project_symbols(project, context);
        }
        fvm_context_destroy(context);
    }
    if (result != FVM_OK)
    {
        free(project);
        return 0;
    }
    playback->reload_project = project;
    return 1;
}


/* EN: Attach one counted pair between VM calls and keep it for later restarts.
 * RU: Подключить пару между вызовами VM и сохранить её для перезапуска. */
static int symbols_commit(FVM_StyxRpcPlayback *playback, size_t swf)
{
    const size_t size = playback->reload_length;
    unsigned char *bytes = playback->reload_bytes;
    unsigned int i;
    PlaybackSymbols *pair;
    if (playback->debug.ticking || swf < 8 || swf >= size)
    {
        return 0;
    }
    for (i = 0; i < playback->map_count; ++i)
    {
        pair = &playback->maps[i];
        if (pair->size == size && pair->swf == swf && !memcmp(pair->pair, bytes, size))
        {
            free(bytes);
            playback->reload_bytes = NULL;
            return 1;
        }
    }
    if (playback->map_count == FVM_PLAYBACK_SYMBOL_PAIRS ||
        fvm_debug_add_swd(playback->context, bytes, swf, bytes + swf, size - swf) != FVM_OK)
    {
        return 0;
    }
    pair = &playback->maps[playback->map_count++];
    pair->pair = bytes;
    pair->swf = swf;
    pair->size = size;
    playback->reload_bytes = NULL;
    playback->symbol_state = 1;
    ++playback->source_epoch;
    fvm_debug_tasks_refresh_sources(playback->debug_tasks, playback->context);
    return 1;
}


/* EN/RU: See playback_internal.h. / См. playback_internal.h. */
int fvm_styxrpc_reload_command(FVM_StyxRpcPlayback *playback, const char *at, size_t left, int symbols)
{
    unsigned long stop;
    static const char *const verbs[] = {"begin ", "bytes ", "commit "};
    size_t verb, group = symbols ? sizeof("symbols-") - 1 : sizeof("reload-") - 1;
    if (playback->reload_project || !playback->context || left <= group ||
        (!symbols && (!playback->debug.sample.stopped || playback->debug.resume ||
        fvm_debug_task_command(playback->debug_tasks, FVM_DEBUG_TASK_IDLE, 0, NULL) >= 0)))
    {
        return 0;
    }
    at += group;
    left -= group;
    for (verb = 0; verb < sizeof(verbs) / sizeof(*verbs); ++verb)
    {
        size_t prefix = strlen(verbs[verb]);
        if (left > prefix && !memcmp(at, verbs[verb], prefix))
        {
            at += prefix;
            left -= prefix;
            break;
        }
    }
    if (verb >= sizeof(verbs) / sizeof(*verbs) || !number(&at, &left, &stop) ||
        stop != (symbols ? playback->source_epoch : playback->debug.sample.stop))
    {
        return 0;
    }
    if (!verb)
    {
        unsigned long length;
        unsigned char *buffer;
        if (!number(&at, &left, &length) || left || !length || length > playback->spec.upload_limit)
        {
            return 0;
        }
        buffer = malloc((size_t)length);
        if (!buffer)
        {
            return 0;
        }
        free(playback->reload_bytes);
        playback->reload_bytes = buffer;
        playback->reload_length = (size_t)length;
        playback->reload_used = 0;
        playback->reload_stop = stop;
        playback->symbol_upload = symbols;
        return 1;
    }
    if (!playback->reload_bytes || playback->reload_stop != stop || playback->symbol_upload != symbols)
    {
        return 0;
    }
    if (verb == 1)
    {
        unsigned long offset;
        size_t index;
        if (!number(&at, &left, &offset) || offset != playback->reload_used ||
            !left || (left & 1U) || left / 2 > playback->reload_length - playback->reload_used)
        {
            return 0;
        }
        for (index = 0; index < left; index += 2)
        {
            int high = hex(at[index]);
            int low = hex(at[index + 1]);
            if (high < 0 || low < 0)
            {
                return 0;
            }
            playback->reload_bytes[offset + index / 2] = (unsigned char)((high << 4) | low);
        }
        playback->reload_used += left / 2;
        return 1;
    }
    if (symbols)
    {
        unsigned long swf;
        return playback->reload_used == playback->reload_length &&
            number(&at, &left, &swf) && !left && symbols_commit(playback, (size_t)swf);
    }
    if (left || playback->reload_used != playback->reload_length || !validate(playback))
    {
        return 0;
    }
    playback->debug.resume = -1; /* Unwind the old activation before replacing its context. */
    return 1;
}
