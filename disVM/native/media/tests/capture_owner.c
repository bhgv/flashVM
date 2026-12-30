/* Copyright (c) 2026 bhgv
 * EN: Deterministic owner lifecycle test for the exact paired microphone controller.
 * RU: Детерминированный тест жизненного цикла точного контроллера парного микрофона.
 */
#include "player_microphone.h"
#include "playback_internal.h"
#include "playback_clock.h"
#include <stdio.h>
#include <string.h>


/* EN: Fake VM-side observations. No VM or transport is executed by this
 * unit test; the companion capture.c uses the real wire and native worker.
 * RU: Наблюдения имитатора VM. Без VM/транспорта в этом модульном тесте;
 * соседний capture.c использует реальный протокол и нативный поток. */
struct FVM_Context
{
    unsigned rate;       /* Script demand. */
    unsigned blocks;     /* Delivered blocks. */
    unsigned mutes;      /* NULL frame callbacks. */
    unsigned grants;     /* Source registrations. */
    unsigned revokes;    /* Terminal source withdrawals. */
};


/* EN: Controllable reader state, intentionally separate from VM observations.
 * RU: Управляемое состояние читателя, отдельно от наблюдений VM. */
struct FVM_PairedMicWorker
{
    unsigned rate;   /* Rate at start. */
    unsigned queued; /* Awaiting test blocks. */
    int stopped;     /* Cancellation requested. */
    int finished;    /* Test permits join. */
};

static FVM_PairedMicWorker reader; /* One controlled mock reader. */
static unsigned starts;            /* Total starts. */
static unsigned joins;             /* Total joins. */
static int fault;                  /* Invalid lifecycle/PCM observed. */
static FVM_Context *reload;        /* Optional movie replacement after dispatch. */


/* EN: Mock worker startup; verify no premature replacement.
 * RU: Имитация запуска читателя; проверить отсутствие преждевременной замены. */
FVM_PairedMicWorker *fvm_paired_mic_start(struct StyxClient *session,
    const FVM_PairedMicSource *source, unsigned rate)
{
    if (!session || !source->data || starts != joins)
    {
        fault = 1;
        return NULL;
    }
    memset(&reader, 0, sizeof(reader));
    reader.rate = rate;
    ++starts;
    return &reader;
}


/* EN: Record cancellation without pretending it has finished.
 * RU: Записать отмену без имитации мгновенного завершения. */
void fvm_paired_mic_stop(FVM_PairedMicWorker *worker)
{
    worker->stopped = 1;
}


/* EN: Copy one controlled test block, refuse canceled reader.
 * RU: Скопировать один тестовый блок, отказ отменённому читателю. */
int fvm_paired_mic_recv(FVM_PairedMicWorker *worker, FVM_PairedMicBlock *block)
{
    if (worker->stopped || worker->finished)
    {
        fault = 1;
        return -1;
    }
    if (!worker->queued)
    {
        return 0;
    }
    --worker->queued;
    block->count = 1;
    block->samples[0] = (short)(100 * starts);
    return 1;
}


/* EN: Only the fixture can mark a reader finished.
 * RU: Только фикстура отмечает завершение читателя. */
int fvm_paired_mic_finished(const FVM_PairedMicWorker *worker)
{
    return worker->finished;
}


/* EN: Detect attempts to join a running worker.
 * RU: Обнаружить попытку ждать работающий поток. */
void fvm_paired_mic_destroy(FVM_PairedMicWorker *worker)
{
    if (!worker->finished)
    {
        fault = 1;
    }
    ++joins;
}


/* EN: Mock existing source registration and withdrawal.
 * RU: Имитация существующей выдачи и отзыва источника. */
FVM_Result fvm_avm1_set_microphone_source(FVM_Context *context, const char *label)
{
    if (label)
    {
        ++context->grants;
    }
    else
    {
        ++context->revokes;
    }
    return FVM_OK;
}


/* EN: Return current script demand in Hz.
 * RU: Вернуть текущий запрос скрипта в Гц. */
FVM_Result fvm_avm1_microphone_rate(FVM_Context *context, unsigned *out)
{
    *out = context->rate;
    return FVM_OK;
}


/* EN: Check exact native PCM, rate and owner delivery.
 * RU: Проверить точный native PCM, частоту и доставку владельцу. */
FVM_Result fvm_avm1_microphone_frame(FVM_Context *context, const FVM_MediaFrame *frame)
{
    if (!frame)
    {
        ++context->mutes;
    }
    else
    {
        if (frame->sample_rate != context->rate || frame->sample_rate != reader.rate ||
            frame->samples != 1 || frame->size != sizeof(short) ||
            frame->channels != 1 || frame->kind != FVM_MEDIA_AUDIO ||
            *(const short *)frame->data != (short)(100 * starts))
        {
            fault = 1;
        }
        ++context->blocks;
    }
    return FVM_OK;
}


/* EN: Mock safe dispatch with optional reentrant movie replacement.
 * RU: Имитация безопасного вызова с возможной заменой фильма после callback. */
FVM_Result fvm_styxrpc_playback_dispatch(FVM_StyxRpcPlayback *playback,
    FVM_PlaybackDispatch dispatch, void *state)
{
    FVM_Result result = FVM_OK;
    if (playback->state != PLAYBACK_RUNNING)
    {
        fault = 1;
        return FVM_ERROR;
    }
    result = dispatch(playback->context, playback->root, state);
    if (reload)
    {
        playback->context = reload;
        reload = NULL;
        ++playback->scene_epoch;
    }
    return result;
}


/* EN: Run one owner turn with a fresh wait budget.
 * RU: Выполнить один проход владельца со свежим бюджетом ожидания. */
static int poll(FVM_PairedMicrophone *mic, FVM_StyxRpcPlayback *playback)
{
    int wait = -1;
    return fvm_paired_microphone_poll(mic, playback, &wait) == FVM_OK &&
        (!mic->worker || (wait >= 0 && wait <= 10)) && !fault;
}

#define CHECK(c) do { if (!(c)) { fprintf(stderr, "capture owner line %d: %s\n", __LINE__, #c); return 1; } } while (0) /* Explicit failure. */


/* EN: Exercise missing option, invalid source, demand, bounded delivery,
 * pause, asynchronous retirement, rate change, reload during callback,
 * terminal failure and no retries for the failed generation.
 * RU: Проверить отсутствие параметра, неверный источник, запрос, бюджет,
 * паузу, асинхронную отмену, смену частоты, замену фильма из callback,
 * терминальный отказ и отсутствие повторов для ошибочного поколения. */
int main(void)
{
    FVM_Context first = {0}, second = {0};
    FVM_StyxRpcPlayback playback = {0};
    FVM_PairedMicrophone mic = {0};
    char *args[] = {"media/audio", "media/audioctl", "48000", "2"};
    char *bad[] = {"../audio", "audioctl", "48000", "2"};
    playback.context = &first;
    playback.scene_epoch = 1;
    playback.state = PLAYBACK_RUNNING;
    CHECK(fvm_paired_microphone_setup(&mic, &first) == FVM_OK && !first.grants);
    CHECK(!fvm_paired_microphone_parse(&mic.source, bad) && !mic.source.data);
    CHECK(fvm_paired_microphone_parse(&mic.source, args));
    mic.session = (struct StyxClient *)&mic; /* Only identity, not dereferenced by mock. */
    CHECK(fvm_paired_microphone_setup(&mic, &first) == FVM_OK && first.grants == 1);
    CHECK(poll(&mic, &playback) && !starts);
    first.rate = 11025;
    CHECK(poll(&mic, &playback) && starts == 1);
    reader.queued = 9;
    CHECK(poll(&mic, &playback) && first.blocks == 4 && reader.queued == 5);
    playback.state = PLAYBACK_PAUSED;
    CHECK(poll(&mic, &playback) && reader.stopped && !joins && first.blocks == 4);
    playback.state = PLAYBACK_RUNNING;
    CHECK(poll(&mic, &playback) && first.mutes == 1 && starts == 1);
    reader.finished = 1;
    CHECK(poll(&mic, &playback) && joins == 1 && starts == 2);
    first.rate = 44100;
    CHECK(poll(&mic, &playback) && reader.stopped && first.mutes == 2);
    reader.finished = 1;
    CHECK(poll(&mic, &playback) && starts == 3 && reader.rate == 44100);
    second.rate = 22050;
    CHECK(fvm_paired_microphone_setup(&mic, &second) == FVM_OK);
    reader.queued = 4;
    reload = &second;
    CHECK(poll(&mic, &playback) && first.blocks == 5 && !second.blocks);
    CHECK(poll(&mic, &playback) && reader.stopped && !second.blocks && !second.mutes);
    reader.finished = 1;
    CHECK(poll(&mic, &playback) && starts == 4 && reader.rate == 22050);
    reader.queued = 1;
    CHECK(poll(&mic, &playback) && second.blocks == 1);
    reader.finished = 1;
    CHECK(poll(&mic, &playback) && joins == 4 && second.revokes == 1);
    CHECK(poll(&mic, &playback) && starts == 4 && second.revokes == 1);
    return 0;
}
