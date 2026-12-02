/* Copyright (c) 2026 bhgv
 * EN: Interpolate corresponding authored paths in the owner context.
 * RU: Интерполяция соответствующих контуров в контексте владельца.
 */
#include "movieclip_morph.hpp"
#include "../core/runtime.hpp"
#include "movieclip_storage.hpp"
#include "../core/execution_work_scope.hpp"

namespace
{
using namespace fvm_movieclip_storage;


/* EN: Interpolate each channel of a packed RGB independently.
 * RU: Интерполировать каналы упакованного RGB независимо. */
double rgb(double from, double to, double ratio)
{
    const unsigned long a = (unsigned long)from, b = (unsigned long)to;
    unsigned long color = 0;
    for (unsigned shift = 0; shift < 24; shift += 8)
    {
        const double first = (a >> shift) & 255UL, last = (b >> shift) & 255UL;
        color |= (unsigned long)std::floor(first + (last - first) * ratio + 0.5) << shift;
    }
    return color;
}


/* [GC:] EN: Copy matching paint records with interpolated scalars; bitmap sources stay shared.
 * RU: Скопировать соответствующие записи контуров с интерполяцией; изображения остаются общими. */
FVM_Result interpolate(FVM_Context *context, const FVM_Value &from, const FVM_Value &to,
    const fvm_detail::string &key, double ratio, unsigned depth, FVM_ExecutionWorkScope &work, FVM_Value &out)
{
    if (from.type != to.type || depth > 5)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Result result = work.step();
    if (result != FVM_OK)
    {
        return result;
    }
    if (from.type == FVM_VALUE_NUMBER)
    {
        double value = from.number + (to.number - from.number) * ratio;
        if (key == "rgb" || key == "lineRgb")
        {
            if (!(from.number >= 0 && from.number <= 0xffffff && to.number >= 0 && to.number <= 0xffffff))
            {
                return FVM_INVALID_ARGUMENT;
            }
            value = rgb(from.number, to.number, ratio);
        }
        else if (key == "r" || key == "g" || key == "b" || key == "a" || key == "ratio")
        {
            value = std::floor(value + 0.5);
        }
        out = number(value);
        return FVM_OK;
    }
    if (from.type != FVM_VALUE_OBJECT || !from.object || !to.object ||
        from.object->owner != context || to.object->owner != context)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (from.object == to.object)
    {
        out = from;
        return FVM_OK;
    }
    const FVM_Object &a = *from.object, &b = *to.object;
    if (a.properties.size() != b.properties.size() || a.indexed.size() != b.indexed.size())
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Object *copy = 0;
    result = fvm_object_create(context, &copy);
    if (result != FVM_OK)
    {
        return result;
    }
    for (Properties::const_iterator i = a.properties.begin(); i != a.properties.end(); ++i)
    {
        Properties::const_iterator match = b.properties.find(i->first);
        if (match == b.properties.end())
        {
            return FVM_INVALID_ARGUMENT;
        }
        FVM_Value value;
        result = interpolate(context, i->second, match->second, i->first, ratio, depth + 1, work, value);
        if (result != FVM_OK)
        {
            return result;
        }
        copy->properties[i->first] = value;
    }
    const fvm_detail::string indexed;
    for (Slots::const_iterator i = a.indexed.begin(); i != a.indexed.end(); ++i)
    {
        Slots::const_iterator match = b.indexed.find(i->first);
        if (match == b.indexed.end())
        {
            return FVM_INVALID_ARGUMENT;
        }
        FVM_Value value;
        result = interpolate(context, i->second, match->second, indexed, ratio, depth + 1, work, value);
        if (result != FVM_OK)
        {
            return result;
        }
        copy->indexed[i->first] = value;
    }
    out = object(copy);
    return FVM_OK;
}
}


/* [GC:] EN/RU: See movieclip_morph.hpp. / См. movieclip_morph.hpp. */
FVM_Result fvm_movieclip_update_morph(FVM_Context *context, FVM_Object *state)
{
    FVM_Object *symbol = 0;
    if (private_object(state, "scene_symbol", symbol) != FVM_OK)
    {
        return FVM_OK;
    }
    Properties::const_iterator end = symbol->properties.find("morph_end_paths");
    if (end == symbol->properties.end())
    {
        return FVM_OK;
    }
    unsigned long ratio = 0;
    const unsigned long maximum = 65535;
    if (state->properties.find("ratio") != state->properties.end() &&
        integer_field(state, "ratio", maximum, ratio) != FVM_OK)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Value existing;
    if (field(state, "morph_applied_ratio", existing) == FVM_OK &&
        existing.type == FVM_VALUE_NUMBER && existing.number == ratio)
    {
        return FVM_OK;
    }

    FVM_Object *start_paths = 0;
    if (private_object(symbol, "paths", start_paths) != FVM_OK || start_paths->owner != context ||
        end->second.type != FVM_VALUE_OBJECT || !end->second.object || end->second.object->owner != context)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Value paths = ratio == maximum ? end->second : object(start_paths);
    if (ratio && ratio < maximum)
    {
        FVM_ExecutionWorkScope work(context);
        const FVM_Result result = interpolate(context, paths, end->second, "", ratio / (double)maximum, 0, work, paths);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    /* [GC:] Publish the visible geometry and its ratio after complete interpolation. */
    Properties next = state->properties;
    next["paths"] = paths;
    next["morph_applied_ratio"] = number(ratio);
    state->properties.swap(next);
    return FVM_OK;
}
