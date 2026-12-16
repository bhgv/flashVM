/* Copyright (c) 2026 bhgv
 * EN: Advertise a smaller Ropen iounit through the bundled Styx wire encoder.
 * RU: Объявить меньший iounit Ropen через кодировщик встроенного Styx.
 */
#define _DEFAULT_SOURCE /* Expose the bundled Inferno headers’ UNIX typedefs. */
#include <lib9.h>
#include <styx.h>
#include "avm2-movies.h"

static pthread_mutex_t profile_lock = PTHREAD_MUTEX_INITIALIZER; /* Serializes access from the fixture's transport threads. */
static unsigned int requested_unit; /* Ropen limit for the active fixture session, or zero to keep the encoded value. */

uint __real_convS2M(Fcall *call, uchar *bytes, uint capacity);


/* EN: Select the data unit advertised by the fixture server's opens.
 * RU: Выбрать размер данных, который сервер проверки объявляет при открытии. */
void test_avm2_loader_iounit(unsigned int unit)
{
    pthread_mutex_lock(&profile_lock);
    requested_unit = unit;
    pthread_mutex_unlock(&profile_lock);
}


/* EN: Encode a copy of call into bytes with capacity, overriding only the open reply's unit.
 * RU: Закодировать копию call в bytes ёмкостью capacity, заменив только размер данных ответа open. */
uint __wrap_convS2M(Fcall *call, uchar *bytes, uint capacity)
{
    Fcall frame = *call;
    if (frame.type == Ropen)
    {
        pthread_mutex_lock(&profile_lock);
        if (requested_unit)
        {
            frame.iounit = requested_unit;
        }
        pthread_mutex_unlock(&profile_lock);
    }
    return __real_convS2M(&frame, bytes, capacity);
}
