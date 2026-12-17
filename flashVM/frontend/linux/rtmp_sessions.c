/* Copyright (c) 2026 bhgv
 * EN: Copy RTMP requests into worker mailboxes and deliver on the VM owner.
 * RU: Копировать запросы RTMP в рабочие очереди и доставлять их владельцу VM.
 */
#include "rtmp_session_internal.h"
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>


/* EN: Drop unpublished media from the superseded play under the queue lock.
 * RU: Сбросить невыданные данные прежнего потока под замком очереди. */
static void clear_media(FVM_RTMPSlot *slot)
{
    free(slot->data);
    slot->data = 0;
    slot->size = slot->capacity = 0;
    slot->play_event = 0;
}


/* EN: Invalidate all work under the lock and interrupt the worker's socket.
 * RU: Отменить все запросы под замком и прервать операции с сокетом. */
static void cancel_slot(FVM_RTMPSlot *slot)
{
    slot->cancel = 1;
    slot->play = 0;
    clear_media(slot);
    fvm_rtmp_queue_clear(&slot->incoming);
    fvm_rtmp_queue_clear(&slot->outgoing);
    if (slot->interrupt >= 0)
    {
        shutdown(slot->interrupt, SHUT_RDWR);
    }
}


/* EN/RU: See rtmp_sessions.h. / См. rtmp_sessions.h. */
FVM_Result fvm_desktop_rtmp_sessions_create(const char *grant, const char *ca_file, FVM_DesktopRTMPSessions **out)
{
    FVM_DesktopRTMPSessions *owner;
    *out = 0;
    if (grant && !fvm_rtmp_endpoint(grant, strlen(grant)))
    {
        return FVM_INVALID_ARGUMENT;
    }
    owner = (FVM_DesktopRTMPSessions *)calloc(1, sizeof(*owner));
    if (!owner)
    {
        return FVM_OUT_OF_MEMORY;
    }
    owner->lock = SDL_CreateMutex();
    if (!owner->lock)
    {
        free(owner);
        return FVM_OUT_OF_MEMORY;
    }
    owner->grant = grant;
    owner->ca_file = ca_file;
    *out = owner;
    return FVM_OK;
}


/* EN/RU: See rtmp_sessions.h. / См. rtmp_sessions.h. */
void fvm_desktop_rtmp_sessions_destroy(FVM_DesktopRTMPSessions *owner)
{
    size_t i;
    if (!owner)
    {
        return;
    }
    SDL_LockMutex(owner->lock);
    for (i = 0; i < FVM_RTMP_SESSION_LIMIT; ++i)
    {
        if (owner->slots[i].thread)
        {
            cancel_slot(owner->slots + i);
        }
    }
    SDL_UnlockMutex(owner->lock);
    for (i = 0; i < FVM_RTMP_SESSION_LIMIT; ++i)
    {
        if (owner->slots[i].thread)
        {
            SDL_WaitThread(owner->slots[i].thread, 0);
        }
    }
    SDL_DestroyMutex(owner->lock);
    free(owner);
}


/* EN: Start a worker in an unused slot with a freshly copied application grant.
 * RU: Запустить поток в свободном слоте с копией адреса разрешённого приложения. */
static FVM_Result connect_slot(FVM_DesktopRTMPSessions *owner, const FVM_AVM1RTMPRequest *request)
{
    size_t i;
    if (!fvm_rtmp_target(request->name, request->size, 0, owner->grant))
    {
        return FVM_INVALID_ARGUMENT;
    }
    for (i = 0; i < FVM_RTMP_SESSION_LIMIT; ++i)
    {
        FVM_RTMPSlot *slot = owner->slots + i;
        if (!slot->thread)
        {
            memset(slot, 0, sizeof(*slot));
            slot->owner = owner;
            slot->interrupt = FVM_RTMP_SESSION_NO_SOCKET;
            slot->session = request->session;
            memcpy(slot->endpoint, request->name, request->size);
            slot->thread = SDL_CreateThread(fvm_rtmp_receive_thread, "flashvm-rtmp", slot);
            return slot->thread ? FVM_OK : FVM_OUT_OF_MEMORY;
        }
    }
    return FVM_UNSUPPORTED;
}


/* EN: Apply a counted operation while the owner holds the mailbox lock.
 * RU: Применить запрос под замком очереди владельца. */
static FVM_Result change_slot(FVM_RTMPSlot *slot, const FVM_AVM1RTMPRequest *request)
{
    if (request->operation == FVM_AVM1_RTMP_CLOSE)
    {
        cancel_slot(slot);
    }
    else if (request->operation == FVM_AVM1_RTMP_STOP)
    {
        if (request->play == slot->play)
        {
            slot->play = 0;
            clear_media(slot);
        }
    }
    else if ((request->operation == FVM_AVM1_RTMP_PLAY || request->operation == FVM_AVM1_RTMP_PLAY_LIVE ||
         (request->operation >= FVM_AVM1_RTMP_PUBLISH_LIVE &&
        request->operation <= FVM_AVM1_RTMP_PUBLISH_APPEND)) && request->play && !slot->cancel && !slot->finished &&
        fvm_rtmp_segment(request->name, request->size))
    {
        slot->play = request->play;
        slot->mode = request->operation;
        memcpy(slot->name, request->name, request->size);
        slot->name[request->size] = 0;
        clear_media(slot);
    }
    else if (request->operation == FVM_AVM1_RTMP_STOP_AUDIO)
    {
        fvm_rtmp_queue_discard(&slot->outgoing, FVM_AVM1_RTMP_SEND_AUDIO, request->play);
    }
    else if (!slot->cancel && !slot->finished && request->name && request->size &&
        (request->operation == FVM_AVM1_RTMP_CALL ||
         (request->operation == FVM_AVM1_RTMP_SEND_SHARED && !request->play &&
          request->size <= FVM_AVM1_RTMP_MAX_COMMAND) ||
         ((request->operation == FVM_AVM1_RTMP_SEND_DATA ||
         request->operation == FVM_AVM1_RTMP_SEND_VIDEO || request->operation == FVM_AVM1_RTMP_SEND_AUDIO) &&
         slot->play == request->play &&
         slot->mode != FVM_AVM1_RTMP_PLAY && slot->mode != FVM_AVM1_RTMP_PLAY_LIVE)))
    {
        return fvm_rtmp_queue_push(&slot->outgoing, request->operation, request->play, request->name, request->size);
    }
    else
    {
        return FVM_INVALID_ARGUMENT;
    }
    return FVM_OK;
}


/* EN/RU: See rtmp_sessions.h. / См. rtmp_sessions.h. */
FVM_Result fvm_desktop_rtmp_sessions_request(const FVM_AVM1RTMPRequest *request, void *userdata)
{
    FVM_DesktopRTMPSessions *owner = (FVM_DesktopRTMPSessions *)userdata;
    FVM_Result result = FVM_NOT_FOUND;
    size_t i;
    SDL_LockMutex(owner->lock);
    if (request->operation == FVM_AVM1_RTMP_CONNECT)
    {
        result = connect_slot(owner, request);
    }
    else
    {
        for (i = 0; i < FVM_RTMP_SESSION_LIMIT; ++i)
        {
            FVM_RTMPSlot *slot = owner->slots + i;
            if (slot->thread && slot->session == request->session)
            {
                result = change_slot(slot, request);
                break;
            }
        }
    }
    SDL_UnlockMutex(owner->lock);
    return result;
}


/* EN: Deliver a detached native snapshot. Ignore retired tickets after reentrant callbacks.
 * RU: Передать отдельную копию событий. Игнорировать номера, отменённые обработчиками. */
static FVM_Result deliver(FVM_Context *context, FVM_RTMPSlot *view)
{
    FVM_Result result = FVM_OK;
    FVM_RTMPMessage *entry;
    if (!view->cancel)
    {
        if (view->opened)
        {
            result = fvm_avm1_rtmp_update(context, view->session, 0, FVM_AVM1_RTMP_OPENED, 0, 0);
        }
        if ((result == FVM_OK || result == FVM_NOT_FOUND) && view->size)
        {
            result = fvm_avm1_rtmp_update(context, view->session, view->play, FVM_AVM1_RTMP_DATA,
                view->data, view->size);
        }
        if ((result == FVM_OK || result == FVM_NOT_FOUND) && view->play_event)
        {
            result = fvm_avm1_rtmp_update(context, view->session, view->play, view->play_event, 0, 0);
        }
        while ((result == FVM_OK || result == FVM_NOT_FOUND) && (entry = fvm_rtmp_queue_pop(&view->incoming)) != 0)
        {
            result = fvm_avm1_rtmp_update(context, view->session, entry->ticket, entry->kind,
                entry->size ? fvm_rtmp_message_body(entry) : 0, entry->size);
            free(entry);
        }
        if ((result == FVM_OK || result == FVM_NOT_FOUND) && view->session_event)
        {
            result = fvm_avm1_rtmp_update(context, view->session, 0, view->session_event, 0, 0);
        }
    }
    fvm_rtmp_queue_clear(&view->incoming);
    if (view->finished)
    {
        fvm_rtmp_queue_clear(&view->outgoing);
    }
    free(view->data);
    return result == FVM_NOT_FOUND ? FVM_OK : result;
}


/* EN/RU: See rtmp_sessions.h. / См. rtmp_sessions.h. */
FVM_Result fvm_desktop_rtmp_sessions_poll(FVM_DesktopRTMPSessions *owner, FVM_Context *context, int *pending)
{
    size_t i;
    if (!owner)
    {
        return FVM_OK;
    }
    for (i = 0; i < FVM_RTMP_SESSION_LIMIT; ++i)
    {
        FVM_Result result;
        FVM_RTMPSlot view, *slot = owner->slots + i;
        SDL_LockMutex(owner->lock);
        view = *slot;
        if (view.finished)
        {
            memset(slot, 0, sizeof(*slot));
        }
        else
        {
            slot->opened = 0;
            slot->data = 0;
            slot->size = slot->capacity = 0;
            slot->play_event = slot->session_event = 0;
            memset(&slot->incoming, 0, sizeof(slot->incoming));
        }
        SDL_UnlockMutex(owner->lock);
        if (view.finished)
        {
            SDL_WaitThread(view.thread, 0);
        }
        else if (view.thread)
        {
            *pending = 1;
        }
        result = deliver(context, &view);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    return FVM_OK;
}
