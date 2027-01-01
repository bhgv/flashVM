/* Copyright (c) 2027 bhgv
 * [GC:] EN: Trusted coordinate records in local FRE callbacks.
 * RU: Доверенные записи координат в локальных вызовах FRE.
 */
#ifndef FVM_FRE_GEOMETRY_HPP
#define FVM_FRE_GEOMETRY_HPP
#include "../core/runtime.hpp"
#include <cfloat>
#include <cstring>

namespace fvm_fre
{


/* [GC:] EN: Return the number of direct scalar fields on a local native
 * Point or Rectangle. Never follow a script-controlled class name.
 * RU: Вернуть число собственных полей локального Point или Rectangle.
 * Не разрешать имена классов через скрипт. */
inline unsigned geometry_fields(FVM_Context *owner, const FVM_Value &value)
{
    if (!owner || value.type != FVM_VALUE_OBJECT || !value.object || value.object->owner != owner)
    {
        return 0;
    }
    const FVM_Object &object = *value.object;
    if (object.resource || object.release_resource || object.metatable ||
        object.callable.callback || object.callable.cfunction || object.invocable.callback ||
        object.constructable.callback || object.script_body.callback)
    {
        return 0;
    }
    return object.resource_kind == FVM_RESOURCE_POINT ? 2U :
        object.resource_kind == FVM_RESOURCE_RECTANGLE ? 4U : 0U;
}


/* EN: Return the name at a checked index below four.
 * RU: Вернуть имя по проверенному индексу меньше четырёх. */
inline const char *coordinate_name(unsigned index)
{
    static const char *const fields[] = {"x","y","width","height"};
    return fields[index];
}


/* EN: Reject implicit conversions and nonfinite coordinates.
 * RU: Отклонить неявные преобразования и неконечные координаты. */
inline bool coordinate_value(const FVM_Value &value)
{
    return value.type == FVM_VALUE_NUMBER && value.number >= -DBL_MAX && value.number <= DBL_MAX;
}
}
#endif
