/* Copyright (c) 2026 bhgv
 * EN: Adapt hosted message workers to a forwarded ordinary file which returns an empty poll.
 * RU: Адаптировать потоки сообщений к обычному выданному файлу с пустыми ответами опроса.
 */
#include "mux.h"
#include <time.h>


/* EN: Read a forwarded file at its confirmed byte offset. Retain the cancellation
 * token across empty polls. The direct player uses its normal deferred read.
 * RU: Читать выданный файл с подтверждённого смещения. Держать жетон отмены
 * при пустых опросах. Прямой плеер использует свой отложенный read. */
static void flashvm_read(int forwarded, StyxFid *file, uint64_t offset, void *bytes,
    size_t size, StyxCancel *cancel, StyxTransfer *result)
{
    if (!forwarded)
    {
        styxclientreadwatch(file, offset, bytes, size, cancel, result);
        return;
    }
    const struct timespec interval = {0, 5000000L};
    *result = (StyxTransfer){.confirmed = 1};
    if (!styxcancelbegin(cancel))
    {
        return;
    }
    while (!styxcancelled(cancel))
    {
        StyxCancel *step = styxcancelstep(cancel);
        if (!step)
        {
            break;
        }
        styxclientreadcancel(file, offset - MESSAGE_WAIT_OFFSET, bytes, size, step, result);
        if (!result->success || !result->confirmed || result->uncertain || result->count)
        {
            break;
        }
        nanosleep(&interval, NULL);
    }
    styxcancelend(cancel);
}


#define styxclientreadwatch(...) flashvm_read(opened->forwarded, __VA_ARGS__) /* Only the private DisVM worker uses this adapter. */
#include "message_workers.inc"
#undef styxclientreadwatch
