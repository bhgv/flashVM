/* Copyright (c) 2026 bhgv
 * EN: Store and validate the portable layer's numeric PBJ snapshot.
 * RU: Хранить и проверять числовой снимок PBJ переносимого слоя.
 */
#include "clip_shader_state.hpp"
#include "base_state.hpp"
#include "movieclip_storage.hpp"
#include "../swf/retained_bytes.hpp"
#include <cfloat>

namespace
{
using namespace fvm_movieclip_storage;

const unsigned long code_slot = 0;       /* EN: Managed counted block. / RU: Управляемый блок. */
const unsigned long first_uniform = 7;   /* EN: First flattened cell. / RU: Первая развёрнутая ячейка. */
const double signed_min = -2147483648.0;  /* EN: Int32 lower bound. / RU: Нижний предел Int32. */
const double signed_max = 2147483647.0;   /* EN: Int32 upper bound. / RU: Верхний предел Int32. */


/* EN: Read a finite numeric slot in the specified inclusive interval.
 * data is borrowed, index is the private field, value changes on success.
 * RU: Прочитать конечную числовую ячейку в заданном интервале.
 * data заимствован, index — закрытое поле, value меняется при успехе. */
bool take(const FVM_Object &data, unsigned long index, double low, double high, double &value)
{
    const Slots::const_iterator slot = data.indexed.find(index);
    if (slot == data.indexed.end() || slot->second.type != FVM_VALUE_NUMBER ||
        !(slot->second.number >= low && slot->second.number <= high))
    {
        return false;
    }
    value = slot->second.number;
    return true;
}
}


/* EN/RU: See clip_shader_state.hpp. / См. clip_shader_state.hpp. */
bool fvm_clip_shader_admit(const FVM_DisplayFilter &spec, size_t &used)
{
    if (spec.kind != FVM_FILTER_SHADER)
    {
        return true;
    }
    if (!spec.shader_textures.empty() || used > FVM_FILTER_MAX_LIST_BYTES ||
        spec.shader_code.empty() || spec.shader_code.size() > FVM_FILTER_MAX_LIST_BYTES - used ||
        spec.shader_input.size() > FVM_PBJ_FLOAT_INPUTS ||
        spec.shader_input.size() > (FVM_FILTER_MAX_LIST_BYTES - used - spec.shader_code.size()) / sizeof(double))
    {
        return false;
    }
    used += spec.shader_code.size() + spec.shader_input.size() * sizeof(double);
    return true;
}


/* [GC:] EN/RU: See clip_shader_state.hpp. / См. clip_shader_state.hpp. */
FVM_Result fvm_clip_shader_store(FVM_Object &data, const FVM_DisplayFilter &spec)
{
    size_t used = 0;
    if (!fvm_clip_shader_admit(spec, used))
    {
        return FVM_INVALID_ARGUMENT;
    }
    /* EN: Runtime graph encoding, not a compiled asset in source control.
     * RU: Кодирование графа во время исполнения, не бинарный ресурс в Git. */
    FVM_Result status = fvm_swf::store_block(data.owner, &data, code_slot,
        spec.shader_code.begin(), spec.shader_code.size());
    if (status != FVM_OK)
    {
        return status;
    }
    data.properties["pbj_filter"] = number(FVM_FILTER_SHADER);
    data.indexed[1] = number(spec.shader_extensions.left);
    data.indexed[2] = number(spec.shader_extensions.top);
    data.indexed[3] = number(spec.shader_extensions.right);
    data.indexed[4] = number(spec.shader_extensions.bottom);
    data.indexed[5] = number(spec.shader_coordinate == FVM_PBJ_GRID_NO_COORDINATE ?
        -1.0 : static_cast<double>(spec.shader_coordinate));
    data.indexed[6] = number(spec.shader_source);
    for (size_t i = 0; i < spec.shader_input.size(); ++i)
    {
        data.indexed[first_uniform + static_cast<unsigned long>(i)] = number(spec.shader_input[i]);
    }
    return FVM_OK;
}


/* EN/RU: See clip_shader_state.hpp. / См. clip_shader_state.hpp. */
FVM_Result fvm_clip_shader_restore(const FVM_Object &data, FVM_DisplayFilter &spec)
{
    const Properties::const_iterator tag = data.properties.find("pbj_filter");
    const Slots::const_iterator code = data.indexed.find(code_slot);
    if (tag == data.properties.end() || tag->second.type != FVM_VALUE_NUMBER ||
        tag->second.number != FVM_FILTER_SHADER || code == data.indexed.end() || data.indexed.size() < first_uniform ||
        data.indexed.size() - first_uniform > FVM_PBJ_FLOAT_INPUTS)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Result status = fvm_swf::load_block(code->second, FVM_FILTER_MAX_LIST_BYTES, spec.shader_code);
    if (status != FVM_OK)
    {
        return status;
    }
    int32_t *const margins[] = {&spec.shader_extensions.left, &spec.shader_extensions.top,
        &spec.shader_extensions.right, &spec.shader_extensions.bottom};
    for (unsigned long i = 0; i < 4; ++i)
    {
        double value = 0;
        if (!take(data, i + 1, signed_min, signed_max, value) ||
            static_cast<int32_t>(value) != value)
        {
            return FVM_INVALID_ARGUMENT;
        }
        *margins[i] = static_cast<int32_t>(value);
    }
    double coordinate = 0;
    double source = 0;
    const size_t count = data.indexed.size() - first_uniform;
    if (!take(data, 5, -1, FVM_PBJ_FLOAT_INPUTS, coordinate) ||
        static_cast<int>(coordinate) != coordinate ||
        (coordinate != -1 && coordinate + 2 > count) ||
        !take(data, 6, 0, 255, source) || static_cast<unsigned int>(source) != source)
    {
        return FVM_INVALID_ARGUMENT;
    }
    spec.shader_coordinate = coordinate == -1 ? FVM_PBJ_GRID_NO_COORDINATE : static_cast<size_t>(coordinate);
    spec.shader_source = static_cast<unsigned int>(source);
    for (unsigned long i = 0; i < count; ++i)
    {
        double cell = 0;
        if (!take(data, first_uniform + i, -FLT_MAX, FLT_MAX, cell))
        {
            return FVM_INVALID_ARGUMENT;
        }
        spec.shader_input.push_back(cell);
    }
    spec.kind = FVM_FILTER_SHADER;
    size_t used = 0;
    return fvm_clip_shader_admit(spec, used) ? FVM_OK : FVM_INVALID_ARGUMENT;
}
