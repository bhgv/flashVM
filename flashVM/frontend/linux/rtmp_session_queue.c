/* Copyright (c) 2026 bhgv
 * EN: Copy bounded RTMP messages between the script owner and the socket worker.
 * RU: Передавать копии ограниченных сообщений RTMP между владельцем и потоком сокета.
 */
#include "rtmp_session_internal.h"
#include <stdlib.h>
#include <string.h>


/* EN/RU: See rtmp_session_internal.h. / См. rtmp_session_internal.h. */
char *fvm_rtmp_message_body(FVM_RTMPMessage *message)
{
    return (char *)(message + 1) + RTMP_MAX_HEADER_SIZE;
}


/* EN/RU: See rtmp_session_internal.h. / См. rtmp_session_internal.h. */
FVM_Result fvm_rtmp_queue_push(FVM_RTMPQueue *queue, unsigned int kind, unsigned long ticket,
    const void *bytes, size_t size)
{
    FVM_RTMPMessage *entry;
    if ((size && !bytes) || queue->size >= FVM_RTMP_SESSION_QUEUE_MAX_ITEMS ||
        size > FVM_RTMP_SESSION_QUEUE_MAX_BYTES - queue->bytes)
    {
        return FVM_UNSUPPORTED;
    }
    entry = (FVM_RTMPMessage *)malloc(sizeof(*entry) + RTMP_MAX_HEADER_SIZE + size);
    if (!entry)
    {
        return FVM_OUT_OF_MEMORY;
    }
    entry->next = 0;
    entry->kind = kind;
    entry->ticket = ticket;
    entry->size = size;
    if (size)
    {
        memcpy(fvm_rtmp_message_body(entry), bytes, size);
    }
    if (queue->last)
    {
        queue->last->next = entry;
    }
    else
    {
        queue->first = entry;
    }
    queue->last = entry;
    ++queue->size;
    queue->bytes += size;
    return FVM_OK;
}


/* EN/RU: See rtmp_session_internal.h. / См. rtmp_session_internal.h. */
FVM_RTMPMessage *fvm_rtmp_queue_pop(FVM_RTMPQueue *queue)
{
    FVM_RTMPMessage *entry = queue->first;
    if (entry)
    {
        queue->first = entry->next;
        if (!queue->first)
        {
            queue->last = 0;
        }
        --queue->size;
        queue->bytes -= entry->size;
    }
    return entry;
}


/* EN/RU: See rtmp_session_internal.h. / См. rtmp_session_internal.h. */
void fvm_rtmp_queue_clear(FVM_RTMPQueue *queue)
{
    FVM_RTMPMessage *entry;
    while ((entry = fvm_rtmp_queue_pop(queue)) != 0)
    {
        free(entry);
    }
}


/* EN/RU: See rtmp_session_internal.h. / См. rtmp_session_internal.h. */
void fvm_rtmp_queue_discard(FVM_RTMPQueue *queue, unsigned int kind, unsigned long ticket)
{
    FVM_RTMPMessage **next = &queue->first, *previous = 0;
    while (*next)
    {
        FVM_RTMPMessage *entry = *next;
        if (entry->kind == kind && entry->ticket == ticket)
        {
            *next = entry->next;
            if (queue->last == entry)
            {
                queue->last = previous;
            }
            queue->bytes -= entry->size;
            --queue->size;
            free(entry);
        }
        else
        {
            previous = entry;
            next = &entry->next;
        }
    }
}
