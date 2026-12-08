/* Copyright (c) 2026 bhgv
 * EN: Stage a counted SWF/SWD replacement while the old debugger stop is retained.
 * RU: Подготовить согласованные SWF и SWD, удерживая прежнюю остановку.
 */
#include "playback_internal.h"
#include "flashvm/source_debug.h"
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


/* EN: Inspect the counted split and validate both images in a private context.
 * RU: Проверить границу и оба образа в отдельном контексте. */
static int validate(FVM_StyxRpcPlayback *playback)
{
    const unsigned char *data = playback->reload_bytes;
    size_t size = playback->reload_length;
    size_t swf;
    FVM_Context *context = NULL;
    FVM_Result result;
    if (size < 12 || memcmp(data, "FWS", 3))
    {
        return 0;
    }
    swf = data[4] | (size_t)data[5] << 8 | (size_t)data[6] << 16 | (size_t)data[7] << 24;
    if (swf < 8 || swf >= size)
    {
        return 0;
    }
    result = fvm_context_create(playback->spec.runtime, &context);
    if (result == FVM_OK)
    {
        result = fvm_load_memory(context, data, swf);
        if (result == FVM_OK)
        {
            result = fvm_debug_load_swd(context, data, swf, data + swf, size - swf);
        }
        fvm_context_destroy(context);
    }
    if (result != FVM_OK)
    {
        return 0;
    }
    playback->reload_swf = swf;
    return 1;
}


/* EN/RU: See playback_internal.h. / См. playback_internal.h. */
int fvm_styxrpc_reload_command(FVM_StyxRpcPlayback *playback, const char *at, size_t left)
{
    unsigned long stop;
    static const char *const verbs[] = {"reload-begin ", "reload-bytes ", "reload-commit "};
    size_t verb;
    if (playback->reload_swf || !playback->debug.sample.stopped || playback->debug.resume ||
        fvm_styxrpc_debug_task_command(playback->debug_tasks, PLAYBACK_TASK_IDLE, 0, NULL) >= 0)
    {
        return 0;
    }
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
        stop != playback->debug.sample.stop)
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
        return 1;
    }
    if (!playback->reload_bytes || playback->reload_stop != stop)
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
    if (left || playback->reload_used != playback->reload_length || !validate(playback))
    {
        return 0;
    }
    playback->debug.resume = -1; /* Unwind the old activation before replacing its context. */
    return 1;
}
