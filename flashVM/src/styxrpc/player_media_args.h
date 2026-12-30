/* Copyright (c) 2026 bhgv
 * EN: Shared strict parsing for explicitly delegated media devices.
 * RU: Общий строгий разбор явно выданных мультимедийных устройств.
 */
#ifndef FVM_PLAYER_MEDIA_ARGS_H
#define FVM_PLAYER_MEDIA_ARGS_H
/* EN: Parse a nonempty decimal number no greater than limit, no signs.
 * RU: Разобрать непустое десятичное число до limit, без знаков. */
static unsigned fvm_media_decimal(const char *text, unsigned limit)
{
    unsigned value = 0;
    while (*text >= '0' && *text <= '9')
    {
        unsigned digit = (unsigned)(*text++ - '0');
        if (digit > limit || value > (limit - digit) / 10U)
        {
            return 0;
        }
        value = value * 10U + digit;
    }
    return *text ? 0 : value;
}


/* EN: Accept only relative mount paths without empty or parent components.
 * RU: Принимать только относительные пути монтирования без пустых или родительских частей. */
static int fvm_media_path(const char *path)
{
    const char *part = path;
    for (;;)
    {
        if (!*path || *path == '/')
        {
            size_t size = (size_t)(path - part);
            if (!size || (size == 1 && part[0] == '.') ||
                (size == 2 && part[0] == '.' && part[1] == '.'))
            {
                return 0;
            }
            if (!*path)
            {
                return 1;
            }
            part = path + 1;
        }
        ++path;
    }
}


#endif
