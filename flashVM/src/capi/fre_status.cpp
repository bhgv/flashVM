/* Copyright (c) 2026 bhgv
 * EN: Any native thread can post copied status text using a live context
 * token. The owner consumes the FIFO. Registry changes and token lookup
 * share a lock. No heap operations or script calls run under the lock.
 * RU: Нативный поток отправляет копию текста по живому токену. Владелец
 * читает очередь FIFO. Поиск и изменение реестра под одной блокировкой.
 * Под ней нет операций с кучей и вызовов скриптов.
 */
#include "fre_context_private.hpp"
#include "fre_frame.hpp"
#include "flashvm/utf8.h"
#include "../../ports/channel_sync.h"
#include <cstring>
#include <new>


/* EN: One fixed, owned event allocated only when submitted.
 * RU: Одна запись фиксированного размера, выделяемая при отправке. */
struct FREStatusNode
{
    FREStatusNode *next; /* FIFO link / Следующее событие. */
    FVM_FREStatus event; /* Independent snapshot / Независимая копия. */
};

namespace
{
FVM_FREContext *registered = 0; /* Live tokens under registry lock / Живые токены под блокировкой. */


/* EN: Wake a native wait loop while registration cannot be withdrawn.
 * A foreign callback must not reenter FRE or block. An accidental C++
 * exception cannot unwind the registry or undo an enqueued event.
 * RU: Разбудить хост, пока регистрация защищена мьютексом. Нельзя входить
 * в FRE или блокироваться. Исключение C++ не отменяет событие и не
 * покидает защищённый участок. */
void signal_status(FVM_FREExtension *extension)
{
    if (extension->status_wake)
    {
        try
        {
            extension->status_wake(extension->status_state);
        }
        catch (...)
        {
            /* The event remains queued. / Событие остаётся в очереди. */
        }
    }
}


/* EN: Accept a bounded NUL-terminated input and copy into a full output
 * field. Embedded bytes after the first NUL are outside this API.
 * RU: Проверить ограниченную входную строку input и скопировать в поле
 * output. Байты после первого нуля не входят в строку этого API. */
bool copy_field(const uint8_t *input, char *output)
{
    if (!input)
    {
        return false;
    }
    size_t length = 0;
    while (length <= FVM_FRE_STATUS_TEXT_LIMIT && input[length])
    {
        ++length;
    }
    if (length > FVM_FRE_STATUS_TEXT_LIMIT ||
        fvm_utf8_validate(reinterpret_cast<const char *>(input), length, 0) != FVM_UTF8_OK)
    {
        return false;
    }
    std::memcpy(output, input, length + 1);
    return true;
}
}


/* EN/RU: See fre_context_private.hpp. / См. fre_context_private.hpp. */
void fvm_fre_status_notify(FVM_FREExtension *extension, void (*wake)(void *), void *state)
{
    fvm_port_registry_lock();
    extension->status_wake = wake;
    extension->status_state = state;
    if (extension->status_pending)
    {
        signal_status(extension);
    }
    fvm_port_registry_unlock();
}


/* EN/RU: See fre_context_private.hpp. / См. fre_context_private.hpp. */
size_t fvm_fre_status_pending(FVM_FREExtension *extension)
{
    fvm_port_registry_lock();
    const size_t pending = extension->status_pending;
    fvm_port_registry_unlock();
    return pending;
}


/* EN: Publish the initialized token of context before the first callback.
 * RU: Опубликовать готовый токен context перед первым обработчиком. */
void fvm_fre_status_register(FVM_FREContext *context)
{
    fvm_port_registry_lock();
    context->registered_next = registered;
    registered = context;
    fvm_port_registry_unlock();
}


/* [GC:] EN: On the owner, remove context or all children of extension in
 * one pass. A producer racing with withdrawal either commits first or sees
 * a missing token. Free the detached list after releasing the registry.
 * RU: В потоке владельца отозвать context либо все экземпляры extension.
 * Параллельная отправка либо завершится раньше, либо не найдёт токен.
 * Освободить отделённый список после снятия блокировки. */
void fvm_fre_status_withdraw(FVM_FREExtension *extension, FVM_FREContext *context)
{
    FREStatusNode *discard = 0;
    fvm_port_registry_lock();
    if (!context)
    {
        extension->status_wake = 0;
        extension->status_state = 0;
    }
    FVM_FREContext **link = &registered;
    while (*link)
    {
        FVM_FREContext *entry = *link;
        if (context ? entry == context : entry->extension == extension)
        {
            *link = entry->registered_next;
            entry->registered_next = 0;
            /* EN: Extension-wide withdrawal is owner detach. The owner
             * heap is being destroyed; do not unpin or dereference it.
             * RU: Общий отзыв означает отсоединение владельца. Куча
             * уничтожается; не снимать закрепление и не разыменовывать. */
            if (!context && entry->script.type == FVM_VALUE_OBJECT)
            {
                fvm_value_undefined(&entry->script);
                entry->script.type = FVM_VALUE_NULL;
            }
            if (entry->tail)
            {
                entry->tail->next = discard;
                discard = entry->head;
                entry->head = 0;
                entry->tail = 0;
                extension->status_pending -= entry->pending;
                entry->pending = 0;
            }
            if (context)
            {
                break;
            }
        }
        else
        {
            link = &entry->registered_next;
        }
    }
    fvm_port_registry_unlock();
    while (discard)
    {
        FREStatusNode *next = discard->next;
        delete discard;
        discard = next;
    }
}


/* EN: Queue code and level for context by token from any thread. Keep no
 * reference to an entry after unlocking, even on a failed submission.
 * RU: Из любого потока поставить code и level в очередь токена context.
 * Не сохранять ссылок на запись после снятия блокировки даже при отказе. */
extern "C" FREResult FREDispatchStatusEventAsync(FREContext context,
    const uint8_t *code, const uint8_t *level)
{
    if (fvm_fre::holding_view())
    {
        return FRE_ILLEGAL_STATE;
    }
    if (!context || !code || !level)
    {
        return FRE_INVALID_ARGUMENT;
    }
    FREStatusNode *node = new (std::nothrow) FREStatusNode();
    if (!node)
    {
        return FRE_INSUFFICIENT_MEMORY;
    }
    if (!copy_field(code, node->event.code) || !copy_field(level, node->event.level))
    {
        delete node;
        return FRE_INVALID_ARGUMENT;
    }
    FREResult result = FRE_INVALID_ARGUMENT;
    fvm_port_registry_lock();
    for (FVM_FREContext *entry = registered; entry; entry = entry->registered_next)
    {
        if (entry->token != context)
        {
            continue;
        }
        if (entry->pending == FVM_FRE_STATUS_LIMIT)
        {
            result = FRE_INSUFFICIENT_MEMORY;
            break;
        }
        if (entry->tail)
        {
            entry->tail->next = node;
        }
        else
        {
            entry->head = node;
        }
        entry->tail = node;
        ++entry->pending;
        ++entry->extension->status_pending;
        result = FRE_OK;
        signal_status(entry->extension);
        break;
    }
    fvm_port_registry_unlock();
    if (result != FRE_OK)
    {
        delete node;
    }
    return result;
}


/* EN: On the idle owner, detach the oldest node of context before copying
 * into out. An empty queue does not change out. No wait for a producer.
 * RU: У свободного владельца отделить первую запись context перед копией
 * в out. Пустая очередь не меняет out. Не ждать отправителя. */
extern "C" FVM_Result fvm_fre_context_poll_status(FVM_FREContext *context, FVM_FREStatus *out)
{
    if (!out || !fvm_fre_status_ready(context))
    {
        return FVM_INVALID_ARGUMENT;
    }
    fvm_port_registry_lock();
    FREStatusNode *node = context->head;
    if (node)
    {
        context->head = node->next;
        --context->pending;
        --context->extension->status_pending;
        if (!context->head)
        {
            context->tail = 0;
        }
    }
    fvm_port_registry_unlock();
    if (!node)
    {
        return FVM_NOT_FOUND;
    }
    *out = node->event;
    delete node;
    return FVM_OK;
}
