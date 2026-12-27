/* Copyright (c) 2026 bhgv
 * EN: Store copied filter parameters in the managed scene graph using only scalars and edges.
 * RU: Хранение копий параметров фильтров в графе сцены только в виде чисел и ссылок.
 */
#include "clip_filter_state.hpp"
#include "clip_shader_state.hpp"
#include "../core/object_root_scope.hpp"
#include "base_state.hpp"
#include "displacement_filter.hpp"
#include "movieclip_storage.hpp"

namespace
{
using namespace fvm_movieclip_storage;

const unsigned long byte_max = 255UL;           /* Highest single color or ratio component. */
const double rgba_max = 4294967295.0;           /* Highest packed byte tuple. */
const double scalar_limit = 1000000.0;          /* Maximum magnitude of a stored real parameter. */
const unsigned int max_quality = 31U;           /* Largest supported blur pass count. */


/* EN: Pack straight color components in an exact integral double.
 * RU: Упаковать компоненты цвета в точно представимое целое double. */
double pack(const FVM_RasterColor &color)
{
    return (double)(((unsigned long)color.r << 24) | ((unsigned long)color.g << 16) |
        ((unsigned long)color.b << 8) | color.a);
}


/* EN: Expand a validated integral color in RGBA order.
 * RU: Распаковать проверенное целое значение цвета в порядке RGBA. */
FVM_RasterColor unpack(double value)
{
    const unsigned long rgba = (unsigned long)value;
    const FVM_RasterColor color = {(unsigned char)(rgba >> 24), (unsigned char)(rgba >> 16),
        (unsigned char)(rgba >> 8), (unsigned char)rgba};
    return color;
}


/* EN: Append a scalar field at the next snapshot slot.
 * RU: Добавить числовое поле в следующую позицию снимка. */
void append(FVM_Object *data, unsigned long &index, double value)
{
    data->indexed[index++] = number(value);
}


/* EN: Read a scalar field with explicit bounds, without evaluating script properties.
 * RU: Прочитать числовое поле в заданных пределах без вызова свойств скрипта. */
bool take(FVM_Object *data, unsigned long &index, double low, double high, double &out)
{
    const Slots::const_iterator slot = data->indexed.find(index++);
    if (slot == data->indexed.end() || slot->second.type != FVM_VALUE_NUMBER ||
        !(slot->second.number >= low && slot->second.number <= high))
    {
        return false;
    }
    out = slot->second.number;
    return true;
}


/* EN: Take a bounded unsigned integer from the next slot.
 * RU: Прочитать из следующей позиции целое неотрицательное число с верхним пределом. */
bool takesize(FVM_Object *data, unsigned long &index, unsigned int maximum, unsigned int &out)
{
    double value = 0;
    if (!take(data, index, 0, maximum, value))
    {
        return false;
    }
    out = (unsigned int)value;
    return value == out;
}


/* [GC:] EN: Copy one filter into an unpublished, prototype-free scene record.
 * RU: Скопировать один фильтр в ещё не опубликованную запись сцены без прототипа. */
FVM_Result store_filter(FVM_Context *context, const FVM_DisplayFilter &spec, FVM_Object *map, FVM_Object **out)
{
    FVM_Object *data = 0;
    const FVM_Result result = fvm_object_create(context, &data);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope root(context, data);
    if (spec.kind == FVM_FILTER_SHADER)
    {
        const FVM_Result stored = fvm_clip_shader_store(*data, spec);
        if (stored == FVM_OK)
        {
            *out = data;
        }
        return stored;
    }
    if (spec.kind == FVM_FILTER_DISPLACEMENT)
    {
        data->properties["displacement"] = number(FVM_FILTER_DISPLACEMENT);
        fvm_displacement_store(data, spec.displacement, map);
        *out = data;
        return FVM_OK;
    }
    unsigned long index = 0;
    const double fields[] = {static_cast<double>(spec.kind), static_cast<double>(spec.passes),
        spec.inner ? 1.0 : 0.0, spec.knockout ? 1.0 : 0.0, spec.composite ? 1.0 : 0.0,
        spec.on_top ? 1.0 : 0.0, spec.clamp ? 1.0 : 0.0, spec.preserve_alpha ? 1.0 : 0.0, spec.blur_x, spec.blur_y, spec.distance, spec.angle, spec.strength,
        spec.divisor, spec.bias, static_cast<double>(spec.columns), static_cast<double>(spec.rows), pack(spec.colors[0]), pack(spec.colors[1]),
        (double)spec.matrix.size(), (double)spec.stops.size()};
    for (size_t i = 0; i < sizeof(fields) / sizeof(fields[0]); ++i)
    {
        append(data, index, fields[i]);
    }
    for (size_t i = 0; i < spec.matrix.size(); ++i)
    {
        append(data, index, spec.matrix[i]);
    }
    for (size_t i = 0; i < spec.stops.size(); ++i)
    {
        append(data, index, spec.stops[i].ratio);
        append(data, index, pack(spec.stops[i].color));
    }
    *out = data;
    return FVM_OK;
}


/* EN: Read one typed scene record with bounded coefficient and gradient lists.
 * RU: Прочитать запись сцены с ограниченными списками коэффициентов и цветов градиента. */
bool restore_filter(FVM_Object *data, FVM_DisplayFilter &spec, FVM_Object *&map)
{
    map = 0;
    if (data->properties.find("pbj_filter") != data->properties.end())
    {
        return fvm_clip_shader_restore(*data, spec) == FVM_OK;
    }
    if (data->properties.find("displacement") != data->properties.end())
    {
        spec.kind = FVM_FILTER_DISPLACEMENT;
        return fvm_displacement_restore(data, spec.displacement, map);
    }
    unsigned long index = 0;
    if (!takesize(data, index, FVM_FILTER_GRADIENT_BEVEL, spec.kind) ||
        !takesize(data, index, max_quality, spec.passes))
    {
        return false;
    }
    bool *const flags[] = {&spec.inner, &spec.knockout, &spec.composite, &spec.on_top, &spec.clamp, &spec.preserve_alpha};
    for (size_t i = 0; i < sizeof(flags) / sizeof(flags[0]); ++i)
    {
        unsigned int flag = 0;
        if (!takesize(data, index, 1, flag))
        {
            return false;
        }
        *flags[i] = flag != 0;
    }
    double *const reals[] = {&spec.blur_x, &spec.blur_y, &spec.distance, &spec.angle, &spec.strength,
        &spec.divisor, &spec.bias};
    for (size_t i = 0; i < sizeof(reals) / sizeof(reals[0]); ++i)
    {
        if (!take(data, index, -scalar_limit, scalar_limit, *reals[i]))
        {
            return false;
        }
    }
    double first = 0, second = 0;
    unsigned int coefficients = 0, stops = 0;
    if (!takesize(data, index, FVM_FILTER_MAX_KERNEL_AXIS, spec.columns) ||
        !takesize(data, index, FVM_FILTER_MAX_KERNEL_AXIS, spec.rows) ||
        !take(data, index, 0, rgba_max, first) || !take(data, index, 0, rgba_max, second) ||
        !takesize(data, index, FVM_FILTER_MAX_KERNEL_AXIS * FVM_FILTER_MAX_KERNEL_AXIS, coefficients) ||
        !takesize(data, index, FVM_FILTER_GRADIENT_STOPS, stops))
    {
        return false;
    }
    const unsigned int expected = spec.kind == FVM_FILTER_CONVOLUTION ? spec.columns * spec.rows :
        spec.kind == FVM_FILTER_COLOR_MATRIX ? FVM_FILTER_MATRIX_VALUES : 0;
    if (expected != coefficients)
    {
        return false;
    }
    spec.colors[0] = unpack(first);
    spec.colors[1] = unpack(second);
    for (unsigned int i = 0; i < coefficients; ++i)
    {
        double coefficient = 0;
        if (!take(data, index, -scalar_limit, scalar_limit, coefficient))
        {
            return false;
        }
        spec.matrix.push_back(coefficient);
    }
    for (unsigned int i = 0; i < stops; ++i)
    {
        FVM_FilterStop stop;
        double color = 0;
        if (!takesize(data, index, byte_max, stop.ratio) || !take(data, index, 0, rgba_max, color))
        {
            return false;
        }
        stop.color = unpack(color);
        spec.stops.push_back(stop);
    }
    return data->indexed.size() == index;
}
}


/* [GC:] EN/RU: See clip_filter_state.hpp. / См. clip_filter_state.hpp. */
FVM_Result fvm_clip_filter_store(FVM_Context *context, const fvm_detail::vector<FVM_DisplayFilter> &values,
    FVM_Object *const *maps, FVM_Value &out)
{
    if (values.size() > FVM_FILTER_MAX_COUNT)
    {
        return FVM_INVALID_ARGUMENT;
    }
    size_t shader_bytes = 0;
    for (size_t i = 0; i < values.size(); ++i)
    {
        if (!fvm_clip_shader_admit(values[i], shader_bytes))
        {
            return FVM_OUT_OF_MEMORY;
        }
    }
    FVM_Object *array = 0;
    const unsigned long count = (unsigned long)values.size();
    FVM_Result result = fvm_array_create_like(context, 0, count, &array);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope root(context, array);
    for (unsigned long i = 0; result == FVM_OK && i < count; ++i)
    {
        FVM_Object *data = 0;
        result = store_filter(context, values[i], maps[i], &data);
        if (result == FVM_OK)
        {
            result = fvm_array_store_own(context, array, i, object(data));
        }
    }
    if (result == FVM_OK)
    {
        out = object(array);
    }
    return result;
}


/* EN/RU: See clip_filter_state.hpp. / См. clip_filter_state.hpp. */
FVM_Result fvm_clip_filter_restore(FVM_Object *array, fvm_detail::vector<FVM_DisplayFilter> &out, FVM_Object **maps)
{
    if (array->indexed.size() > FVM_FILTER_MAX_COUNT)
    {
        return FVM_INVALID_ARGUMENT;
    }
    size_t shader_bytes = 0;
    for (unsigned long i = 0; i < array->indexed.size(); ++i)
    {
        const Slots::const_iterator slot = array->indexed.find(i);
        FVM_DisplayFilter filter;
        if (slot == array->indexed.end() || slot->second.type != FVM_VALUE_OBJECT || !slot->second.object ||
            slot->second.object->owner != array->owner || !restore_filter(slot->second.object, filter, maps[i]))
        {
            return FVM_INVALID_ARGUMENT;
        }
        if (!fvm_clip_shader_admit(filter, shader_bytes))
        {
            return FVM_INVALID_ARGUMENT;
        }
        out.push_back(filter);
    }
    return FVM_OK;
}
