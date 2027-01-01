/* Copyright (c) 2027 bhgv
 * EN: Read plain visible scalars for display geometry without invoking a getter.
 * RU: Читать открытые числовые поля геометрии, не вызывая геттеров.
 */
#ifndef FVM_MOVIECLIP_NUMERIC_HPP
#define FVM_MOVIECLIP_NUMERIC_HPP
#include "../core/runtime.hpp"
#include "../core/property_lookup.hpp"
#include "../capi/scene3d_clip_state.hpp"
#include "movieclip_viewport.hpp"
#include <cfloat>
#include <cmath>
#include <cstring>

namespace fvm_movieclip_numbers
{


/* EN: Match ordinary lookup of an exact non-index name. Hidden properties,
 * older case-folding movies and values requiring coercion use the full bridge.
 * RU: Повторить поиск точного неиндексного имени. Скрытые поля, старые версии
 * без учёта регистра и значения с преобразованием используют обычный путь. */
inline bool scalar(FVM_Object &object, const char *name, double &out)
{
    FVM_Context *context = object.owner;
    if (!context || (context->swf_loaded && context->swf_info.version < FVM_SWF_VERSION_7))
    {
        return false;
    }
    const size_t size = std::strlen(name);
    const FVM_Value *field = object.properties.get_bytes(name, size);
    if (!field || field->type != FVM_VALUE_NUMBER || field->metatable || !(std::fabs(field->number) <= DBL_MAX))
    {
        return false;
    }
    if (!object.attributes.empty())
    {
        const fvm_detail::map<fvm_detail::string, unsigned int>::const_iterator flags =
            object.attributes.find_bytes(name, size);
        if (flags != object.attributes.end() && (flags->second & fvm_property_visibility_mask(context)))
        {
            return false;
        }
    }
    out = field->number;
    return true;
}


/* EN: Read plain translations without running a getter or converting a guest
 * value. A nontrivial transform or viewport needs the full coordinate path.
 * RU: Прочитать простой перенос без геттеров и преобразований значений VM.
 * Для сложной матрицы или области просмотра нужен полный расчёт координат. */
inline bool translation(FVM_Object &clip, FVM_Object &data, double &x, double &y)
{
    if (clip.metatable || !clip.accessors.empty() ||
        data.properties.get_bytes("basis_x", sizeof("basis_x") - 1) ||
        data.properties.get_bytes(fvm_scene3d_detail::PoseKey, std::strlen(fvm_scene3d_detail::PoseKey)) ||
        fvm_movieclip_viewport::value(data, fvm_movieclip_viewport::Scroll).type == FVM_VALUE_OBJECT)
    {
        return false;
    }
    const char *const keys[] = {"_x", "_y", "_xscale", "_yscale", "_rotation"};
    double local[5];
    for (size_t i = 0; i < sizeof(keys) / sizeof(*keys); ++i)
    {
        if (!scalar(clip, keys[i], local[i]))
        {
            return false;
        }
    }
    x += local[0];
    y += local[1];
    return local[2] == 100 && local[3] == 100 && local[4] == 0;
}
}
#endif
