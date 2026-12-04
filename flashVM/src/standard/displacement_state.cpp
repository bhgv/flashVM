/* Copyright (c) 2026 bhgv
 * EN: Encode displacement settings and the live BitmapData reference in managed scene records.
 * RU: Хранить параметры смещения и ссылку на BitmapData в управляемых записях сцены.
 */
#include "displacement_filter.hpp"
#include "bitmap_state.hpp"
#include "movieclip_storage.hpp"

namespace
{
using namespace fvm_movieclip_storage;


/* EN: Read a normalized numeric field without coercion. / RU: Прочитать нормализованное число без преобразования. */
bool field(FVM_Object *state, unsigned long index, double low, double high, double &out)
{
    const Slots::const_iterator slot = state->indexed.find(index);
    if (slot == state->indexed.end() || slot->second.type != FVM_VALUE_NUMBER ||
        !(slot->second.number >= low && slot->second.number <= high))
    {
        return false;
    }
    out = slot->second.number;
    return true;
}
}


/* [GC:] EN/RU: See displacement_filter.hpp. / См. displacement_filter.hpp. */
void fvm_displacement_store(FVM_Object *state, const FVM_Displacement &parameters, FVM_Object *map)
{
    using namespace fvm_movieclip_storage;
    FVM_Value bitmap;
    fvm_value_undefined(&bitmap);
    if (map)
    {
        bitmap = object(map);
    }
    state->indexed[FVM_DISPLACEMENT_MAP_SLOT] = bitmap;
    state->indexed[FVM_DISPLACEMENT_MAP_X_SLOT] = number(parameters.map_x);
    state->indexed[FVM_DISPLACEMENT_MAP_Y_SLOT] = number(parameters.map_y);
    state->indexed[FVM_DISPLACEMENT_COMPONENT_X_SLOT] = number(parameters.component_x);
    state->indexed[FVM_DISPLACEMENT_COMPONENT_Y_SLOT] = number(parameters.component_y);
    state->indexed[FVM_DISPLACEMENT_SCALE_X_SLOT] = number(parameters.scale_x);
    state->indexed[FVM_DISPLACEMENT_SCALE_Y_SLOT] = number(parameters.scale_y);
    state->indexed[FVM_DISPLACEMENT_MODE_SLOT] = number(parameters.mode);
    const FVM_RasterColor &color = parameters.color;
    const unsigned long rgb = (static_cast<unsigned long>(color.r) << 16) |
        (static_cast<unsigned long>(color.g) << 8) | color.b;
    state->indexed[FVM_DISPLACEMENT_COLOR_SLOT] = number(rgb);
    state->indexed[FVM_DISPLACEMENT_ALPHA_SLOT] = number(color.a);
}


/* [GC:] EN/RU: See displacement_filter.hpp. / См. displacement_filter.hpp. */
bool fvm_displacement_restore(FVM_Object *state, FVM_Displacement &parameters, FVM_Object *&map)
{
    using namespace fvm_movieclip_storage;
    if (!state || state->indexed.size() != FVM_DISPLACEMENT_SLOT_COUNT)
    {
        return false;
    }
    const Slots::const_iterator slot = state->indexed.find(FVM_DISPLACEMENT_MAP_SLOT);
    map = 0;
    if (slot == state->indexed.end())
    {
        return false;
    }
    const FVM_Value &value = slot->second;
    if (value.type == FVM_VALUE_OBJECT && value.object && value.object->owner == state->owner &&
        value.object->resource_kind == FVM_RESOURCE_BITMAP_DATA)
    {
        map = value.object;
    }
    else if (value.type != FVM_VALUE_UNDEFINED)
    {
        return false;
    }
    long *const integers[] = {&parameters.map_x, &parameters.map_y, &parameters.component_x, &parameters.component_y};
    for (unsigned int i = 0; i < sizeof(integers) / sizeof(integers[0]); ++i)
    {
        double value = 0;
        if (!field(state, FVM_DISPLACEMENT_MAP_X_SLOT + i, FVM_DISPLACEMENT_INT_MIN, FVM_DISPLACEMENT_INT_MAX, value) ||
            value != static_cast<long>(value))
        {
            return false;
        }
        *integers[i] = static_cast<long>(value);
    }
    double mode = 0, rgb = 0, alpha = 0;
    if (!field(state, FVM_DISPLACEMENT_SCALE_X_SLOT, -FVM_DISPLACEMENT_SCALE_MAX, FVM_DISPLACEMENT_SCALE_MAX,
            parameters.scale_x) ||
        !field(state, FVM_DISPLACEMENT_SCALE_Y_SLOT, -FVM_DISPLACEMENT_SCALE_MAX, FVM_DISPLACEMENT_SCALE_MAX,
            parameters.scale_y) ||
        !field(state, FVM_DISPLACEMENT_MODE_SLOT, FVM_DISPLACEMENT_WRAP, FVM_DISPLACEMENT_COLOR, mode) ||
        !field(state, FVM_DISPLACEMENT_COLOR_SLOT, 0, FVM_DISPLACEMENT_MAX_RGB, rgb) ||
        !field(state, FVM_DISPLACEMENT_ALPHA_SLOT, 0, 255, alpha) ||
        mode != static_cast<unsigned int>(mode) || rgb != static_cast<unsigned long>(rgb) ||
        alpha != static_cast<unsigned int>(alpha))
    {
        return false;
    }
    parameters.mode = static_cast<unsigned int>(mode);
    const unsigned long packed = static_cast<unsigned long>(rgb);
    parameters.color.r = static_cast<unsigned char>(packed >> 16);
    parameters.color.g = static_cast<unsigned char>(packed >> 8);
    parameters.color.b = static_cast<unsigned char>(packed);
    parameters.color.a = static_cast<unsigned char>(alpha);
    return true;
}
