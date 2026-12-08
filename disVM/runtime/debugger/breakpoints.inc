/* Copyright (c) 2026 bhgv
 * EN: Install exact Dis module coordinates under the selected resident's latch.
 * RU: Ставить точные координаты модулей Dis под замком выбранного резидента.
 */


/* EN: Decode one ASCII hex nibble, returning -1 for any other byte.
 * RU: Декодировать одну hex-цифру ASCII, для остальных байтов вернуть -1. */
static int point_nibble(unsigned char digit)
{
    if (digit >= '0' && digit <= '9')
    {
        return digit - '0';
    }
    if (digit >= 'a' && digit <= 'f')
    {
        return digit - 'a' + 10;
    }
    return -1;
}


/* EN: Decode one counted, NUL-free module name without opening it in the namespace.
 * RU: Декодировать имя модуля без нулевых байтов и без открытия в пространстве имён. */
static int point_module(const char *hex, char path[DVM_DIAG_PATH_BYTES])
{
    const size_t size = strlen(hex);
    if (!size || (size & 1) || size / 2 >= DVM_DIAG_PATH_BYTES)
    {
        return 0;
    }
    for (size_t i = 0; i < size; i += 2)
    {
        const int hi = point_nibble((unsigned char)hex[i]);
        const int lo = point_nibble((unsigned char)hex[i + 1]);
        if (hi < 0 || lo < 0 || (!hi && !lo))
        {
            return 0;
        }
        path[i / 2] = (char)((hi << 4) | lo);
    }
    path[size / 2] = 0;
    return 1;
}


/* EN: Validate a PC and optional exact module name. A deferred point is checked
 * against the real module extent at its owner checkpoint.
 * RU: Проверить PC и необязательное точное имя модуля. Отложенная точка
 * проверяется по размеру реального модуля в контрольной точке владельца. */
static int set_debug_point(DebugTarget *target, const char *suffix, int enabled, int guarded)
{
    const DVM_DiagnosticLocation *location = &target->location;
    char path[DVM_DIAG_PATH_BYTES];
    DebugCondition condition = {0};
    char *end;
    if (*suffix != ' ' || !isdigit((unsigned char)suffix[1]))
    {
        return 0;
    }
    errno = 0;
    const long pc = strtol(suffix + 1, &end, 10);
    if (errno || pc < 0 || pc > INT_MAX)
    {
        return 0;
    }
    const int current = (location->flags & (DVM_LOCATION_VALID | DVM_LOCATION_PATH_TRUNCATED)) ==
        DVM_LOCATION_VALID && location->path[0];
    if (*end == ' ')
    {
        const char *start = end + 1;
        size_t length = strcspn(start, " ");
        char hex[DVM_DIAG_PATH_BYTES * 2];
        if (length >= sizeof(hex))
        {
            return 0;
        }
        memcpy(hex, start, length);
        hex[length] = 0;
        if (!point_module(hex, path))
        {
            return 0;
        }
        const char *tail = start + length;
        if (guarded)
        {
            if (tail[0] != ' ' || !isdigit((unsigned char)tail[1]))
            {
                return 0;
            }
            errno = 0;
            long instructions = strtol(tail + 1, &end, 10);
            if (errno || instructions <= pc || instructions > INT_MAX || *end != ' ' ||
                !dvm_debug_decode_condition(&condition, end + 1))
            {
                return 0;
            }
            condition.instructions = (int)instructions;
        }
        else if (*tail)
        {
            return 0;
        }
    }
    else if (!*end && current && !guarded)
    {
        strcpy(path, location->path);
    }
    else
    {
        return 0;
    }
    if (enabled && current && !strcmp(path, location->path) &&
        (pc >= location->nprog || (guarded && condition.instructions != location->nprog)))
    {
        return 0;
    }
    for (unsigned i = 0; i < target->point_count; ++i)
    {
        if (target->points[i].pc == pc && !strcmp(target->points[i].path, path))
        {
            if (!enabled)
            {
                target->points[i] = target->points[--target->point_count];
            }
            else
            {
                target->points[i].condition = condition;
            }
            return 1;
        }
    }
    if (enabled)
    {
        if (target->point_count == DVM_DEBUG_POINTS)
        {
            return 0;
        }
        DebugPoint *entry = target->points + target->point_count++;
        entry->pc = (int)pc;
        entry->condition = condition;
        strcpy(entry->path, path);
    }
    return 1;
}
