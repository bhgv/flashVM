/* Copyright (c) 2026 bhgv
 * EN: Fence a cancellable DisVM input reader by running movie generation.
 * RU: Привязка отменяемого читателя ввода DisVM к поколению фильма.
 */
#include "player_input.h"
#include "player_media_args.h"
#include "playback_internal.h"
#include "playback_clock.h"
#include "flashvm/touch.h"
#include <stdio.h>
#include <string.h>

#define INPUT_OWNER_POLL_MS 10 /* Idle wait with live worker. */


/* EN/RU: Contract in player_input.h. / Контракт в player_input.h. */
unsigned fvm_paired_input_kinds(const char *text)
{
    unsigned mask = 0;
    while (text && *text)
    {
        const char *end = strchr(text, ',');
        size_t length = end ? (size_t)(end - text) : strlen(text);
        unsigned bit = 0;
        if (length == 8 && !memcmp(text, "keyboard", length))
        {
            bit = FVM_PAIRED_KEYBOARD;
        }
        else if (length == 5 && !memcmp(text, "mouse", length))
        {
            bit = FVM_PAIRED_MOUSE;
        }
        else if (length == 5 && !memcmp(text, "touch", length))
        {
            bit = FVM_PAIRED_TOUCH;
        }
        if (!bit || (mask & bit))
        {
            return 0;
        }
        mask |= bit;
        if (!end)
        {
            return mask;
        }
        text = end + 1;
    }
    return 0;
}


/* EN: Only filter validated records. RESET releases all admitted state.
 * RU: Фильтровать только проверенные записи. RESET снимает всё принятое состояние. */
static int accepts(unsigned mask, unsigned kind)
{
    switch (kind)
    {
    case STYXRPC_INPUT_KEY:
    case STYXRPC_INPUT_TEXT:
        return !mask || (mask & FVM_PAIRED_KEYBOARD);
    case STYXRPC_INPUT_POINTER:
    case STYXRPC_INPUT_WHEEL:
        return !mask || (mask & FVM_PAIRED_MOUSE);
    case STYXRPC_INPUT_TOUCH:
        return !mask || (mask & FVM_PAIRED_TOUCH);
    default:
        return kind == STYXRPC_INPUT_RESET;
    }
}


/* EN/RU: Contract in player_input.h. / Контракт в player_input.h. */
int fvm_paired_input_parse(FVM_PairedInputSource *source, char *const *args)
{
    FVM_PairedInputSource parsed = {0};
    parsed.data = args[0];
    parsed.control = args[1];
    parsed.contacts = fvm_media_decimal(args[2], STYXRPC_INPUT_MAX_CONTACTS);
    if (!fvm_media_path(parsed.data) || !fvm_media_path(parsed.control) ||
        !strcmp(parsed.data, parsed.control) || (!parsed.contacts && strcmp(args[2], "0")))
    {
        return 0;
    }
    *source = parsed;
    return 1;
}


/* EN: Clear owner state after withdrawal; no synthetic click.
 * RU: Сбросить состояние после отзыва, без искусственных щелчков. */
static FVM_Result reset(FVM_Context *context, FVM_Object *root, void *state)
{
    FVM_PairedInput *input = state;
    (void)root;
    input->reset_pending = 0;
    input->admitted = 0;
    return fvm_paired_input_reset(context, &input->delivery);
}


/* EN: Publish actual verified input capability before accepting events.
 * RU: Объявить проверенную возможность ввода до допуска событий. */
static FVM_Result admit(FVM_Context *context, FVM_Object *root, void *state)
{
    FVM_PairedInput *input = state;
    (void)root;
    input->delivery.contacts = accepts(input->source.kinds, STYXRPC_INPUT_TOUCH) ? input->source.contacts : 0;
    input->delivery.ignore_key_pointer = !accepts(input->source.kinds, STYXRPC_INPUT_POINTER);
    return fvm_input_set_max_touch_points(context, input->delivery.contacts);
}


/* EN: Borrow one event and delivery state only through owner callback.
 * RU: Заимствовать событие и состояние только во время callback владельца. */
typedef struct Delivery
{
    FVM_PairedInputDelivery *state; /* Owner state. */
    StyxRpcInputEvent event; /* Copied record, no native pointers. */
} Delivery;


/* EN: Dispatch one record; playback handles debugger/reload after return.
 * RU: Доставить одну запись; playback обработает отладчик/перезагрузку. */
static FVM_Result deliver(FVM_Context *context, FVM_Object *root, void *state)
{
    Delivery *delivery = state;
    return fvm_paired_input_deliver(context, root, delivery->state, &delivery->event);
}


/* EN: Keep refusal sticky for the current movie, no fallback.
 * RU: Фиксировать отказ текущего фильма, без fallback. */
static void fail_input(FVM_PairedInput *input)
{
    input->unavailable = 1;
    input->reset_pending = 1;
    fputs("flashvm_styx_player: DisVM input unavailable\n", stderr);
}


/* EN/RU: Contract in player_input.h. / Контракт в player_input.h. */
FVM_Result fvm_paired_input_poll(FVM_PairedInput *input, FVM_StyxRpcPlayback *playback,
    int *wait_ms, int *changed)
{
    int running;
    unsigned delivered;
    FVM_Result result;
    if (!input->source.data)
    {
        return FVM_OK;
    }
    if (input->epoch != playback->scene_epoch)
    {
        input->epoch = playback->scene_epoch;
        input->unavailable = 0;
        input->admitted = 0;
        input->reset_pending = 0;
        memset(&input->delivery, 0, sizeof(input->delivery));
    }
    running = playback->state == PLAYBACK_RUNNING;
    if (input->worker && !input->retiring && (!running || input->worker_epoch != input->epoch))
    {
        input->retiring = 1;
        fvm_paired_input_stop(input->worker);
        if (input->worker_epoch == input->epoch)
        {
            input->reset_pending = 1;
        }
    }
    if (input->worker && !input->retiring && input->worker_epoch == input->epoch &&
        fvm_paired_input_stopped(input->worker))
    {
        input->retiring = 1;
        fail_input(input);
    }
    if (input->worker && fvm_paired_input_finished(input->worker))
    {
        if (!input->retiring && input->worker_epoch == input->epoch)
        {
            fail_input(input);
        }
        fvm_paired_input_destroy(input->worker);
        input->worker = NULL;
        input->retiring = 0;
    }
    if (running && input->reset_pending)
    {
        *wait_ms = 0;
        if (changed)
        {
            *changed = 1;
        }
        return fvm_styxrpc_playback_dispatch(playback, reset, input);
    }
    if (running && !input->unavailable && !input->worker)
    {
        input->worker = fvm_paired_input_start(input->session, &input->source);
        if (!input->worker)
        {
            fail_input(input);
            *wait_ms = 0;
            return fvm_styxrpc_playback_dispatch(playback, reset, input);
        }
        input->worker_epoch = input->epoch;
    }
    if (!input->worker)
    {
        return FVM_OK;
    }
    if (*wait_ms < 0 || *wait_ms > INPUT_OWNER_POLL_MS)
    {
        *wait_ms = INPUT_OWNER_POLL_MS;
    }
    if (!running || input->retiring || !fvm_paired_input_admitted(input->worker))
    {
        return FVM_OK;
    }
    if (!input->admitted)
    {
        input->admitted = 1;
        result = fvm_styxrpc_playback_dispatch(playback, admit, input);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    for (delivered = 0; delivered < FVM_PAIRED_INPUT_TURN &&
        playback->state == PLAYBACK_RUNNING && playback->scene_epoch == input->epoch; ++delivered)
    {
        Delivery delivery;
        delivery.state = &input->delivery;
        if (!fvm_paired_input_take(input->worker, &delivery.event))
        {
            break;
        }
        *wait_ms = 0;
        if (!accepts(input->source.kinds, delivery.event.kind))
        {
            continue;
        }
        if (changed)
        {
            *changed = 1;
        }
        result = fvm_styxrpc_playback_dispatch(playback, deliver, &delivery);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    return FVM_OK;
}
