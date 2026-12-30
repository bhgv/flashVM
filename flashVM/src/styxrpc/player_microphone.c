/* Copyright (c) 2026 bhgv
 * EN: Deliver remote capture only to its live movie, on the VM owner.
 * RU: Доставлять удалённый захват только его живому фильму у владельца VM.
 */
#include "player_microphone.h"
#include "player_media_args.h"
#include "playback_internal.h"
#include "playback_clock.h"
#include <stdio.h>
#include <string.h>

#define MIC_OWNER_POLL_MS 10     /* Maximum owner sleep while a reader needs service. */
#define MIC_OWNER_BATCH 4U       /* Bound one owner turn to four PCM callbacks. */


/* EN/RU: See player_microphone.h. / См. player_microphone.h. */
int fvm_paired_microphone_parse(FVM_PairedMicSource *source, char *const *args)
{
    FVM_PairedMicSource parsed;
    parsed.data = args[0];
    parsed.control = args[1];
    parsed.rate = fvm_media_decimal(args[2], FVM_PAIRED_MIC_INPUT_MAX);
    parsed.channels = fvm_media_decimal(args[3], 2U);
    if (!fvm_media_path(parsed.data) || !fvm_media_path(parsed.control) ||
        !strcmp(parsed.data, parsed.control) ||
        parsed.rate < FVM_PAIRED_MIC_INPUT_MIN || !parsed.channels)
    {
        return 0;
    }
    *source = parsed;
    return 1;
}


/* EN/RU: See player_microphone.h. / См. player_microphone.h. */
FVM_Result fvm_paired_microphone_setup(FVM_PairedMicrophone *mic, FVM_Context *context)
{
    return mic->source.data ? fvm_avm1_set_microphone_source(context, "DisVM microphone") : FVM_OK;
}


/* EN: Owner callback: clear source after a terminal error or notify mute
 * after a deliberate pause. Dispatch may reload the movie.
 * RU: Callback владельца: отозвать источник при ошибке либо отметить
 * паузу. Вызов может заменить фильм. */
static FVM_Result notify_capture(FVM_Context *context, FVM_Object *root, void *state)
{
    FVM_PairedMicrophone *mic = state;
    (void)root;
    mic->mute_pending = 0;
    return mic->unavailable ? fvm_avm1_set_microphone_source(context, NULL) :
        fvm_avm1_microphone_frame(context, NULL);
}


/* EN: Deliver one copied, rate-matched frame on the current owner. The
 * borrowed frame and its data are live only for this dispatch.
 * RU: Передать один скопированный кадр подходящей частоты владельцу.
 * Заимствованный кадр и данные живут только в течение вызова. */
static FVM_Result deliver(FVM_Context *context, FVM_Object *root, void *state)
{
    const FVM_MediaFrame *frame = state;
    (void)root;
    return fvm_avm1_microphone_frame(context, frame);
}


/* EN: Latch failure until another movie is prepared. No fallback or retry storm.
 * RU: Зафиксировать ошибку до нового фильма. Без fallback или цикла повторов. */
static void fail_capture(FVM_PairedMicrophone *mic)
{
    mic->unavailable = 1;
    mic->mute_pending = 1;
    fputs("flashvm_styx_player: DisVM microphone unavailable\n", stderr);
}


/* EN/RU: See player_microphone.h. / См. player_microphone.h. */
FVM_Result fvm_paired_microphone_poll(FVM_PairedMicrophone *mic,
    FVM_StyxRpcPlayback *playback, int *wait_ms)
{
    unsigned rate = 0;
    unsigned i;
    FVM_Result result;
    int running;
    if (!mic->source.data)
    {
        return FVM_OK;
    }
    if (mic->epoch != playback->scene_epoch)
    {
        mic->epoch = playback->scene_epoch;
        mic->unavailable = 0;
        mic->mute_pending = 0;
    }
    running = playback->state == PLAYBACK_RUNNING;
    if (running && !mic->unavailable)
    {
        result = fvm_avm1_microphone_rate(playback->context, &rate);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    if (mic->worker && !mic->retiring &&
        (!running || rate != mic->rate || mic->worker_epoch != mic->epoch))
    {
        mic->retiring = 1;
        fvm_paired_mic_stop(mic->worker);
        if (mic->epoch == mic->worker_epoch && !mic->unavailable)
        {
            mic->mute_pending = 1;
        }
    }
    if (mic->worker && fvm_paired_mic_finished(mic->worker))
    {
        if (!mic->retiring && mic->epoch == mic->worker_epoch)
        {
            fail_capture(mic);
        }
        fvm_paired_mic_destroy(mic->worker);
        mic->worker = NULL;
        mic->retiring = 0;
    }
    if (running && mic->mute_pending)
    {
        /* Do not use any old movie state after an AS notification. */
        *wait_ms = 0;
        return fvm_styxrpc_playback_dispatch(playback, notify_capture, mic);
    }
    if (running && rate && !mic->unavailable && !mic->worker)
    {
        mic->worker = fvm_paired_mic_start(mic->session, &mic->source, rate);
        if (!mic->worker)
        {
            fail_capture(mic);
            *wait_ms = 0;
            return fvm_styxrpc_playback_dispatch(playback, notify_capture, mic);
        }
        mic->worker_epoch = mic->epoch;
        mic->rate = rate;
    }
    if (mic->worker)
    {
        if (*wait_ms < 0 || *wait_ms > MIC_OWNER_POLL_MS)
        {
            *wait_ms = MIC_OWNER_POLL_MS;
        }
        if (!mic->retiring && running)
        {
            for (i = 0; i < MIC_OWNER_BATCH; ++i)
            {
                FVM_PairedMicBlock block;
                FVM_MediaFrame frame = {0};
                result = fvm_avm1_microphone_rate(playback->context, &rate);
                if (result != FVM_OK)
                {
                    return result;
                }
                if (rate != mic->rate)
                {
                    *wait_ms = 0;
                    break;
                }
                if (fvm_paired_mic_recv(mic->worker, &block) != 1)
                {
                    break;
                }
                frame.kind = FVM_MEDIA_AUDIO;
                frame.data = (const unsigned char *)block.samples;
                frame.size = block.count * sizeof(short);
                frame.sample_rate = rate;
                frame.channels = 1;
                frame.samples = block.count;
                result = fvm_styxrpc_playback_dispatch(playback, deliver, &frame);
                if (result != FVM_OK)
                {
                    return result;
                }
                if (playback->scene_epoch != mic->epoch || playback->state != PLAYBACK_RUNNING)
                {
                    *wait_ms = 0;
                    break;
                }
            }
        }
    }
    return FVM_OK;
}
