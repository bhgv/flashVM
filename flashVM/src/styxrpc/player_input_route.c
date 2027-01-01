/* Copyright (c) 2026 bhgv
 * EN: Owner-local input authority handover and status; DisVM never falls back.
 * RU: Смена источника ввода у владельца и статус; без fallback DisVM.
 */
#define _POSIX_C_SOURCE 200809L
#include "player_input_route.h"
#include "playback_internal.h"
#include <stdio.h>
#include <string.h>

#define INPUT_HANDOVER_POLL_MS 10 /* Idle recheck during worker retirement. */


/* EN: Canonical route spelling for commands and status.
 * RU: Каноническое имя маршрута для команд и состояния. */
static const char *route_name(FVM_PairedInputRoute route)
{
    return route == FVM_PAIRED_ROUTE_DISVM ? "disvm" : "flashvm";
}


/* EN/RU: Contract in player_input_route.h. / Контракт в player_input_route.h. */
void fvm_paired_route_init(FVM_PairedInput *input, FVM_PairedView *view)
{
    FVM_PairedInputRoute route = input->source.initial_route;
    if (route == FVM_PAIRED_ROUTE_DEFAULT)
    {
        route = input->source.data ? FVM_PAIRED_ROUTE_DISVM : FVM_PAIRED_ROUTE_FLASHVM;
    }
    input->route = input->requested = route;
    if (input->source.data && !input->source.kinds)
    {
        input->source.kinds = FVM_PAIRED_KEYBOARD | FVM_PAIRED_MOUSE | FVM_PAIRED_TOUCH;
    }
    input->granted_kinds = input->requested_kinds = input->source.kinds;
    fvm_paired_view_input_route(view, route == FVM_PAIRED_ROUTE_DISVM, 0);
}


/* EN/RU: Contract in player_input_route.h. / Контракт в player_input_route.h. */
int fvm_paired_route_request(FVM_PairedInput *input, const char *bytes, size_t size)
{
    if (size < 6 || memcmp(bytes, "input ", 6))
    {
        return -1;
    }
    if (size == sizeof("input flashvm") - 1 && !memcmp(bytes, "input flashvm", size))
    {
        input->requested = FVM_PAIRED_ROUTE_FLASHVM;
        input->requested_kinds = input->source.kinds;
        return 1;
    }
    if (input->source.data && size >= sizeof("input disvm") - 1 &&
        !memcmp(bytes, "input disvm", sizeof("input disvm") - 1))
    {
        unsigned kinds = input->granted_kinds;
        if (size != sizeof("input disvm") - 1)
        {
            char list[sizeof("keyboard,mouse,touch")];
            size_t length = size - sizeof("input disvm");
            if (bytes[sizeof("input disvm") - 1] != ' ' || !length || length >= sizeof(list) ||
                memchr(bytes + sizeof("input disvm"), 0, length))
            {
                return 0;
            }
            memcpy(list, bytes + sizeof("input disvm"), length);
            list[length] = 0;
            kinds = fvm_paired_input_kinds(list);
            if (!kinds || (kinds & ~input->granted_kinds))
            {
                return 0;
            }
        }
        input->requested_kinds = kinds;
        input->requested = FVM_PAIRED_ROUTE_DISVM;
        return 1;
    }
    return 0;
}


/* EN: Changing the filter on the same stream also retires held input.
 * RU: Смена фильтра в том же потоке тоже снимает удержанные кнопки. */
static int route_pending(const FVM_PairedInput *input)
{
    return input->requested != input->route || input->requested_kinds != input->source.kinds;
}


/* EN: Append a complete optional field in canonical order if it fits.
 * RU: При наличии места добавить целое поле в фиксированном порядке. */
static void append_kinds(char *bytes, size_t capacity, size_t *used, const char *name, unsigned kinds)
{
    int keyboard = (kinds & FVM_PAIRED_KEYBOARD) != 0;
    int mouse = (kinds & FVM_PAIRED_MOUSE) != 0;
    int touch = (kinds & FVM_PAIRED_TOUCH) != 0;
    size_t left = capacity - *used;
    int count = snprintf(bytes + *used, left, "input.disvm.%s=%s%s%s%s%s\n", name,
        keyboard ? "keyboard" : "", keyboard && mouse ? "," : "", mouse ? "mouse" : "",
        (keyboard || mouse) && touch ? "," : "", touch ? "touch" : "");
    if (count > 0 && (size_t)count < left)
    {
        *used += (size_t)count;
    }
    else if (left)
    {
        bytes[*used] = 0;
    }
}


/* EN/RU: Contract in player_input_route.h. / Контракт в player_input_route.h. */
int fvm_paired_route_snapshot(const FVM_PairedInput *input, char *bytes, size_t capacity, size_t *used)
{
    const char *status = input->switching || route_pending(input) ? "switching" :
        input->route == FVM_PAIRED_ROUTE_FLASHVM ? "local" :
        input->unavailable ? "unavailable" :
        input->retiring ? "retiring" : input->admitted ? "ready" : "waiting";
    int count = snprintf(bytes, capacity, "input.route=%s\ninput.requested=%s\ninput.state=%s\ninput.disvm=%d\n",
        route_name(input->route), route_name(input->requested), status, input->source.data != NULL);
    if (count < 0 || (size_t)count >= capacity)
    {
        /* EN: A bounded snapshot may omit an optional trailing status block.
         * RU: Ограниченный снимок может пропустить необязательный хвост статуса. */
        *used = 0;
        return 1;
    }
    *used = (size_t)count;
    append_kinds(bytes, capacity, used, "kinds", input->source.kinds);
    append_kinds(bytes, capacity, used, "requested", input->requested_kinds);
    append_kinds(bytes, capacity, used, "grant", input->granted_kinds);
    return 1;
}


/* EN: Cancel old guest state on the VM owner, including a local press that
 * is not tracked by DVI1. A callback can request a later route or reload.
 * RU: Отозвать старый ввод у владельца VM, включая локальное нажатие
 * вне трекера DVI1. Callback может запросить другой маршрут или reload. */
static FVM_Result cancel_route(FVM_Context *context, FVM_Object *root, void *data)
{
    FVM_PairedInput *input = data;
    (void)root;
    return input->route == FVM_PAIRED_ROUTE_FLASHVM ?
        fvm_paired_input_reset_local(context, &input->delivery) :
        fvm_paired_input_reset(context, &input->delivery);
}


/* EN/RU: Contract in player_input_route.h. / Контракт в player_input_route.h. */
FVM_Result fvm_paired_route_poll(FVM_PairedInput *input, FVM_PairedView *view,
    FVM_StyxRpcPlayback *playback, int *wait_ms, int *changed)
{
    if (!input->switching && route_pending(input))
    {
        input->switching = 1;
        input->switch_reset_done = 0;
        input->switch_epoch = playback->scene_epoch;
        fvm_paired_view_input_route(view, 1, 1);
        fvm_paired_input_stop(input->worker);
    }
    if (input->switching)
    {
        if (input->worker && !fvm_paired_input_finished(input->worker))
        {
            if (*wait_ms < 0 || *wait_ms > INPUT_HANDOVER_POLL_MS)
            {
                *wait_ms = INPUT_HANDOVER_POLL_MS;
            }
            return FVM_OK;
        }
        fvm_paired_input_destroy(input->worker);
        input->worker = NULL;
        input->retiring = 0;
        /* EN: Do not execute guest cancel in a paused/debugger context.
         * RU: Не выполнять гостевой cancel в контексте паузы/отладчика. */
        if (playback->context && playback->state != PLAYBACK_RUNNING)
        {
            return FVM_OK;
        }
        if (playback->context && !input->switch_reset_done && playback->scene_epoch == input->switch_epoch)
        {
            unsigned long epoch = playback->scene_epoch;
            FVM_Result result;
            if (input->epoch != epoch && input->route == FVM_PAIRED_ROUTE_DISVM)
            {
                memset(&input->delivery, 0, sizeof(input->delivery));
            }
            input->switch_reset_done = 1;
            result = fvm_styxrpc_playback_dispatch(playback, cancel_route, input);
            if (result != FVM_OK)
            {
                return result;
            }
            /* EN: A callback may replace/stop the movie; never arm a route
             * into a stopped owner. Reconsider on the next running turn.
             * RU: Callback может сменить/остановить фильм; не допускать
             * маршрут в остановленного владельца. Проверить на новом такте. */
            if (playback->state != PLAYBACK_RUNNING || playback->scene_epoch != epoch)
            {
                return FVM_OK;
            }
        }
        memset(&input->delivery, 0, sizeof(input->delivery));
        input->epoch = playback->scene_epoch;
        input->admitted = input->unavailable = input->reset_pending = 0;
        input->route = input->requested;
        input->source.kinds = input->requested_kinds;
        input->switching = 0;
        fvm_paired_view_input_route(view, input->route == FVM_PAIRED_ROUTE_DISVM, 0);
        *wait_ms = 0;
        if (changed)
        {
            *changed = 1;
        }
    }
    return input->route == FVM_PAIRED_ROUTE_DISVM ?
        fvm_paired_input_poll(input, playback, wait_ms, changed) : FVM_OK;
}
