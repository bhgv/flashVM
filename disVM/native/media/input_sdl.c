/* Copyright (c) 2026 bhgv
 * EN: Focus admission and bounded transfer from SDL owner to deferred VFS.
 * RU: Допуск по фокусу и ограниченная передача от владельца SDL в VFS.
 */
#include "input_sdl_internal.h"
#include <stdlib.h>
#include <string.h>


/* EN/RU: Contract in input_sdl_internal.h. / Контракт в input_sdl_internal.h. */
void dvm_sdl_input_clear(DvmSdlInput *source)
{
    memset(source->key, 0, sizeof(source->key));
    memset(source->holds, 0, sizeof(source->holds));
    memset(source->buttons, 0, sizeof(source->buttons));
    memset(source->touch, 0, sizeof(source->touch));
    source->wheel_fraction = 0;
    source->x = 0;
    source->y = 0;
}


/* EN: Clear ring, mapper and wake any deferred receiver under source mutex.
 * RU: Очистить очередь, mapper и разбудить читателя под mutex источника. */
static void discard(DvmSdlInput *source)
{
    source->head = 0;
    source->count = 0;
    dvm_sdl_input_clear(source);
    SDL_CondBroadcast(source->ready);
}


/* EN/RU: Contract in input_sdl.h. / Контракт в input_sdl.h. */
DvmSdlInput *dvm_sdl_input_create_unbound(unsigned contacts)
{
    DvmSdlInput *source;
    if (contacts > STYXRPC_INPUT_MAX_CONTACTS)
    {
        return NULL;
    }
    source = calloc(1, sizeof(*source));
    if (!source)
    {
        return NULL;
    }
    source->mutex = SDL_CreateMutex();
    source->ready = SDL_CreateCond();
    if (!source->mutex || !source->ready)
    {
        dvm_sdl_input_destroy(source);
        return NULL;
    }
    source->contacts = contacts;
    return source;
}


/* EN/RU: Contract in input_sdl.h. / Контракт в input_sdl.h. */
DvmSdlInput *dvm_sdl_input_create(Uint32 window_id, unsigned width, unsigned height,
    unsigned contacts, int focused)
{
    DvmSdlInput *source;
    if (!window_id)
    {
        return NULL;
    }
    source = dvm_sdl_input_create_unbound(contacts);
    if (!source || !dvm_sdl_input_bind(source, window_id, width, height, focused))
    {
        dvm_sdl_input_destroy(source);
        return NULL;
    }
    return source;
}


/* EN: Fresh data-fid admission; no stale input or pre-existing holds.
 * RU: Новый допуск data-fid, без старого ввода/предыдущих удержаний. */
static int open_input(void *state, void **handle)
{
    DvmSdlInput *source = state;
    if (!source || !handle || SDL_LockMutex(source->mutex))
    {
        return 0;
    }
    int ok = !source->active && !source->retired;
    if (ok)
    {
        discard(source);
        source->active = 1;
        source->failed = 0;
        *handle = source;
    }
    SDL_UnlockMutex(source->mutex);
    return ok;
}


/* EN: Deferred reader takes one complete event, checking cancellation outside
 * the lock; condition wait releases lock, timeout bounds idle cancellation.
 * RU: Отложенный читатель берёт событие, проверяет отмену вне mutex;
 * condition освобождает mutex, timeout ограничивает ожидание отмены. */
static int recv_input(void *handle, StyxRpcInputEvent *event, DvmInputCancel cancel, void *state)
{
    DvmSdlInput *source = handle;
    while (!cancel(state))
    {
        if (SDL_LockMutex(source->mutex))
        {
            return 0;
        }
        if (!source->active || source->retired || source->failed)
        {
            SDL_UnlockMutex(source->mutex);
            return 0;
        }
        if (source->count)
        {
            *event = source->ring[source->head];
            source->head = (source->head + 1U) % DVM_SDL_INPUT_QUEUE;
            --source->count;
            SDL_UnlockMutex(source->mutex);
            return 1;
        }
        int waited = SDL_CondWaitTimeout(source->ready, source->mutex, DVM_SDL_INPUT_WAIT_MS);
        SDL_UnlockMutex(source->mutex);
        if (waited != 0 && waited != SDL_MUTEX_TIMEDOUT)
        {
            return 0;
        }
    }
    return 0;
}


/* EN: Release capture after deferred reader has retired; publication stays.
 * RU: Закрыть захват после отложенного чтения; публикация остаётся. */
static void close_input(void *handle)
{
    DvmSdlInput *source = handle;
    if (!SDL_LockMutex(source->mutex))
    {
        source->active = 0;
        discard(source);
        SDL_UnlockMutex(source->mutex);
    }
}


/* EN: Handle lifecycle only for the selected window (or the explicit SDL
 * app background notification). Return +1 for reset, -1 for withdrawal.
 * RU: Жизненный цикл выбранного окна (или SDL background приложения).
 * +1 для сброса, -1 для отзыва. */
static int lifecycle(DvmSdlInput *source, const SDL_Event *event)
{
    if (event->type == SDL_APP_WILLENTERBACKGROUND || event->type == SDL_APP_DIDENTERBACKGROUND)
    {
        source->focused = 0;
        return 1;
    }
    if (event->type != SDL_WINDOWEVENT || event->window.windowID != source->window)
    {
        return 0;
    }
    switch (event->window.event)
    {
    case SDL_WINDOWEVENT_FOCUS_GAINED:
        source->focused = 1;
        return 0;
    case SDL_WINDOWEVENT_FOCUS_LOST:
    case SDL_WINDOWEVENT_HIDDEN:
    case SDL_WINDOWEVENT_MINIMIZED:
        source->focused = 0;
        return 1;
    case SDL_WINDOWEVENT_CLOSE:
        return -1;
    default:
        return 0;
    }
}


/* EN: Copy validated normalized record; overflow poisons the entire fid,
 * not just one keyboard/button release. Caller holds the lock.
 * RU: Скопировать проверенную запись; переполнение отзывает весь fid,
 * а не только одно отпускание. Вызывающий держит mutex. */
static int publish(DvmSdlInput *source, int result, const StyxRpcInputEvent *event)
{
    if (result > 0)
    {
        unsigned char bytes[STYXRPC_INPUT_BYTES];
        if (source->count == DVM_SDL_INPUT_QUEUE || !styxrpc_input_encode(event, bytes, sizeof(bytes)))
        {
            result = -1;
        }
        else
        {
            unsigned tail = (source->head + source->count) % DVM_SDL_INPUT_QUEUE;
            source->ring[tail] = *event;
            ++source->count;
            SDL_CondSignal(source->ready);
        }
    }
    if (result < 0)
    {
        source->failed = 1;
        discard(source);
    }
    return result;
}


/* EN/RU: Contract in input_sdl.h. / Контракт в input_sdl.h. */
int dvm_sdl_input_bind(DvmSdlInput *source, Uint32 window_id, unsigned width,
    unsigned height, int focused)
{
    int ok;
    if (!source || (focused != 0 && focused != 1) ||
        (window_id ? (!width || !height || width > DVM_SDL_INPUT_MAX_EXTENT ||
            height > DVM_SDL_INPUT_MAX_EXTENT) : (width || height || focused)) ||
        SDL_LockMutex(source->mutex))
    {
        return 0;
    }
    ok = !source->retired;
    if (ok && (source->window != window_id || source->width != width || source->height != height))
    {
        StyxRpcInputEvent event = {0};
        discard(source);
        source->window = window_id;
        source->width = width;
        source->height = height;
        source->focused = focused;
        if (source->active && !source->failed)
        {
            event.kind = STYXRPC_INPUT_RESET;
            ok = publish(source, 1, &event) == 1;
        }
    }
    ok = ok && !(source->active && source->failed);
    SDL_UnlockMutex(source->mutex);
    return ok;
}


/* EN: Map event with caller holding the mutex. Unbound publications ignore
 * all SDL events, including zero IDs. Preserve lifecycle and fault fencing.
 * RU: Преобразовать событие под mutex. Без окна игнорировать все события,
 * в том числе нулевые ID. Сохранить lifecycle и ошибки потока. */
static int feed_locked(DvmSdlInput *source, const SDL_Event *event,
    const DvmSdlInputTransform *transform)
{
    int prior = source->focused;
    int change = source->window ? lifecycle(source, event) : 0;
    int result = 0;
    StyxRpcInputEvent normalized = {0};
    if (change < 0)
    {
        source->retired = 1;
        discard(source);
    }
    if (source->retired || (source->active && source->failed))
    {
        result = -1;
    }
    else if (source->active && source->window)
    {
        if (change > 0 && prior)
        {
            dvm_sdl_input_clear(source);
            normalized.kind = STYXRPC_INPUT_RESET;
            result = 1;
        }
        else if (!change && source->focused)
        {
            result = dvm_sdl_input_map(source, event, transform, &normalized);
        }
        result = publish(source, result, &normalized);
    }
    return result;
}


/* EN/RU: Contract in input_sdl.h. / Контракт в input_sdl.h. */
int dvm_sdl_input_feed_transformed(DvmSdlInput *source, const SDL_Event *event,
    const DvmSdlInputTransform *transform)
{
    int result;
    if (!source || !event || SDL_LockMutex(source->mutex))
    {
        return -1;
    }
    result = feed_locked(source, event, transform);
    SDL_UnlockMutex(source->mutex);
    return result;
}


/* EN/RU: Contract in input_sdl.h. / Контракт в input_sdl.h. */
int dvm_sdl_input_feed(DvmSdlInput *source, const SDL_Event *event, const DvmSdlInputView *view)
{
    DvmSdlInputTransform transform;
    const DvmSdlInputTransform *mapping = NULL;
    int result;
    if (!source || !event || SDL_LockMutex(source->mutex))
    {
        return -1;
    }
    if (view && view->width > 0 && view->height > 0)
    {
        transform.touch_width = view->window_width;
        transform.touch_height = view->window_height;
        transform.scale_x = (double)source->width / view->width;
        transform.scale_y = (double)source->height / view->height;
        transform.offset_x = -(double)view->x * transform.scale_x;
        transform.offset_y = -(double)view->y * transform.scale_y;
        mapping = &transform;
    }
    result = feed_locked(source, event, mapping);
    SDL_UnlockMutex(source->mutex);
    return result;
}


/* EN/RU: Contract in input_sdl.h. / Контракт в input_sdl.h. */
int dvm_sdl_input_admitted(DvmSdlInput *source)
{
    if (!source || SDL_LockMutex(source->mutex))
    {
        return 0;
    }
    int ready = source->active && !source->failed && !source->retired;
    SDL_UnlockMutex(source->mutex);
    return ready;
}


/* EN/RU: Contract in input_sdl.h. / Контракт в input_sdl.h. */
void dvm_sdl_input_retire(DvmSdlInput *source)
{
    if (source && !SDL_LockMutex(source->mutex))
    {
        source->retired = 1;
        discard(source);
        SDL_UnlockMutex(source->mutex);
    }
}


/* EN/RU: Contract in input_sdl.h. / Контракт в input_sdl.h. */
void dvm_sdl_input_destroy(DvmSdlInput *source)
{
    if (source)
    {
        SDL_DestroyCond(source->ready);
        SDL_DestroyMutex(source->mutex);
        free(source);
    }
}

const DvmInputDriver dvm_input_sdl = {open_input, recv_input, close_input}; /* Borrow source. */


/* EN/RU: Contract in input_sdl.h. / Контракт в input_sdl.h. */
DvmInputTree *dvm_sdl_input_tree_create(DvmSdlInput *source)
{
    return source ? dvm_input_tree_create(&dvm_input_sdl, source, source->contacts) : NULL;
}
