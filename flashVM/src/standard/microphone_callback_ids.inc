/* Copyright (c) 2026 bhgv
 * EN: Stable native callback identity mapping.
 * RU: Стабильное отображение идентификаторов нативных вызовов.
 */

/* EN/RU: See microphone.hpp. / См. microphone.hpp. */
unsigned long callback_id(FVM_NativeFunction callback)
{
    if (callback == get || callback == names)
    {
        return callback_base + (callback == names ? 1UL : 0UL);
    }
    for (size_t i = 0; i < member_count; ++i)
    {
        if (callback == members[i].invoke)
        {
            return callback_base + 2UL + i;
        }
    }
    return 0;
}


/* EN/RU: See microphone.hpp. / См. microphone.hpp. */
FVM_NativeFunction callback_from_id(unsigned long id)
{
    if (id == callback_base || id == callback_base + 1UL)
    {
        return id == callback_base ? get : names;
    }
    return id >= callback_base + 2UL && id - callback_base - 2UL < member_count ?
        members[id - callback_base - 2UL].invoke : 0;
}
