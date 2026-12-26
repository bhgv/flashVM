/* Copyright (c) 2026 bhgv
 * [GC:] EN: Snapshot native gradient data into a staged retained paint.
 * RU: Скопировать нативные данные градиента во временный сохраняемый стиль.
 */
#include "graphics_gradient_data.hpp"
#include "../avm2/graphics_data_value.hpp"
#include "../avm2/graphics_gradient.hpp"
#include "../avm2/core_members.hpp"
#include "../avm2/loader_state.hpp"
#include "../core/numeric_words.hpp"
#include "../standard/movieclip_storage.hpp"
#include <cmath>

namespace
{
using namespace fvm_avm2;


/* EN: Borrow the record's own native Array and logical length. Do not query
 * inherited fields, custom accessors or conversions in a staged batch.
 * RU: Заимствовать нативный Array записи и его логическую длину. Не читать
 * наследуемые поля и геттеры, не выполнять приведения во временном пакете. */
FVM_Result array_field(FVM_Context *context, FVM_Object &record, GradientField field,
    const FVM_Object *&array, unsigned int &count)
{
    const FVM_Value value = load_slot(&record, graphics_data_slot(field));
    if (!array_receiver(context, value))
    {
        return FVM_INVALID_ARGUMENT;
    }
    const FVM_Object &source = *value.object;
    const FVM_Value &length = source.resource_result;
    if (!source.resource_result_valid || length.type != FVM_VALUE_NUMBER ||
        !(length.number >= 1 && length.number <= FVM_GRADIENT_MAX_STOPS) ||
        length.number != std::floor(length.number))
    {
        return FVM_INVALID_ARGUMENT;
    }
    array = &source;
    count = static_cast<unsigned int>(length.number);
    return FVM_OK;
}


/* EN: Copy one own numeric array element and charge the existing shared work
 * counter. Sparse, inherited and nonnumeric elements are explicit errors.
 * RU: Скопировать собственный числовой элемент и списать общий бюджет.
 * Разреженные, наследуемые и нечисловые элементы — явная ошибка. */
FVM_Result array_number(FVM_ExecutionWorkScope &work, const FVM_Object &array,
    unsigned int index, double &out)
{
    const FVM_Result status = work.step();
    if (status != FVM_OK)
    {
        return status;
    }
    const fvm_movieclip_storage::Slots::const_iterator value = array.indexed.find(index);
    if (value == array.indexed.end() || value->second.type != FVM_VALUE_NUMBER)
    {
        return FVM_INVALID_ARGUMENT;
    }
    out = value->second.number;
    return FVM_OK;
}


/* EN: Read the bounded parallel arrays and reuse the AS3 stop encoder.
 * RU: Прочитать ограниченные параллельные массивы общим кодером точек AS3. */
FVM_Result snapshot_stops(FVM_Context *context, FVM_ExecutionWorkScope &work,
    FVM_Object &record, size_t &remaining, FVM_GradientStop *stops, unsigned int &count)
{
    const GradientField fields[] = {GradientColors, GradientAlphas, GradientRatios};
    const FVM_Object *arrays[3];
    unsigned int sizes[3];
    for (size_t i = 0; i < 3; ++i)
    {
        const FVM_Result status = array_field(context, record, fields[i], arrays[i], sizes[i]);
        if (status != FVM_OK)
        {
            return status;
        }
    }
    if (sizes[0] != sizes[1] || sizes[0] != sizes[2])
    {
        return FVM_INVALID_ARGUMENT;
    }
    const size_t total = 3U * sizes[0];
    if (total > remaining)
    {
        return FVM_OUT_OF_MEMORY;
    }
    remaining -= total;
    for (unsigned int i = 0; i < sizes[0]; ++i)
    {
        double values[3];
        for (size_t component = 0; component < 3; ++component)
        {
            const FVM_Result status = array_number(work, *arrays[component], i, values[component]);
            if (status != FVM_OK)
            {
                return status;
            }
        }
        if (pack_graphics_gradient_stop(fvm_numeric_word(values[0]), values[1], values[2],
                i ? stops + i - 1 : 0, stops[i]) != GradientValid)
        {
            return FVM_INVALID_ARGUMENT;
        }
    }
    count = sizes[0];
    return FVM_OK;
}
}


/* [GC:] EN/RU: See graphics_gradient_data.hpp. / См. graphics_gradient_data.hpp. */
FVM_Result fvm_graphics_batch_gradient(FVM_Context *context, FVM_ExecutionWorkScope &work,
    FVM_Object &record, FVM_Object &data, size_t &remaining, bool stroke)
{
    using namespace fvm_avm2;
    FVM_ClipGradient style = FVM_ClipGradient();
    if (configure_graphics_gradient(context, load_slot(&record, graphics_data_slot(GradientKind)),
            load_slot(&record, graphics_data_slot(GradientMatrix)),
            load_slot(&record, graphics_data_slot(GradientSpread)),
            load_slot(&record, graphics_data_slot(GradientInterpolation)), style) != GradientValid)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (style.type == FVM_GRADIENT_RADIAL)
    {
        const FVM_Value focal = load_slot(&record, graphics_data_slot(GradientFocal));
        if (focal.type != FVM_VALUE_NUMBER || !(std::fabs(focal.number) < FVM_GRADIENT_FOCAL_LIMIT))
        {
            return FVM_INVALID_ARGUMENT;
        }
        style.focal = focal.number;
    }
    FVM_GradientStop stops[FVM_GRADIENT_MAX_STOPS];
    const FVM_Result status = snapshot_stops(context, work, record, remaining, stops, style.count);
    if (status != FVM_OK)
    {
        return status;
    }
    style.stops = stops;
    return fvm_movieclip_publish_gradient(data, style, stroke);
}
