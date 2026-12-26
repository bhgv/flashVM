/* Copyright (c) 2026 bhgv
 * EN: Shared enum representation validation for shaping and bidi.
 * RU: Общая проверка представления enum для шейпинга и bidi.
 */
#ifndef FVM_FONT_DIRECTION_HPP
#define FVM_FONT_DIRECTION_HPP
#include "flashvm/font.h"
#include <cstring>


/* EN: Inspect borrowed C enum bytes before loading potentially invalid C++ enum values.
 * RU: Проверить байты входного enum C до загрузки потенциально неверного enum C++. */
inline bool valid_shape_direction(const FVM_TextDirection &direction)
{
    for (int value = 0; value <= 2; ++value)
    {
        FVM_TextDirection candidate = (FVM_TextDirection)value;
        if (!std::memcmp(&direction, &candidate, sizeof(candidate)))
        {
            return true;
        }
    }
    return false;
}
#endif
