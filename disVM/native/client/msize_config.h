/* Copyright (c) 2026 bhgv
 * EN: Read the hosted process's optional complete Styx message ceiling.
 * RU: Прочитать необязательный предел сообщения Styx для хостового процесса.
 */
#ifndef STYX_MSIZE_CONFIG_H
#define STYX_MSIZE_CONFIG_H
#include <limits.h>
#include <stdlib.h>

/* EN: Return the local STYX_MSIZE decimal byte limit, or fallback if absent.
 * Invalid input yields zero for rejection by the session constructor.
 * RU: Вернуть локальный предел STYX_MSIZE в байтах либо fallback при отсутствии.
 * При неверном вводе вернуть ноль для отказа конструктора сессии. */
static unsigned styxconfiguredmsize(unsigned fallback)
{
    const char *text = getenv("STYX_MSIZE");
    unsigned size = 0;
    if (!text)
    {
        return fallback;
    }
    for (; *text; ++text)
    {
        if (*text < '0' || *text > '9' || size > (UINT_MAX - (*text - '0')) / 10U)
        {
            return 0;
        }
        size = 10U * size + (*text - '0');
    }
    return size;
}
#endif
