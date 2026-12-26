/* Copyright (c) 2026 bhgv
 * EN: Share the private viewport and backing color between AS3 and the display renderer.
 * RU: Связать внутреннюю область показа и цвет фона AS3 с отрисовщиком сцены.
 */
#ifndef FVM_MOVIECLIP_VIEWPORT_HPP
#define FVM_MOVIECLIP_VIEWPORT_HPP /* Private display properties. */
#include "movieclip_storage.hpp"

#define FVM_MOVIECLIP_VIEWPORT_RGB_MASK 0xFFFFFFUL /* Discard alpha from an opaque backing color. */

namespace fvm_movieclip_viewport
{
/* Keep these keys on the traced display state, outside public properties. */
const fvm_detail::string Scroll("avm2ScrollRect"); /* Copied Rectangle, null when disabled. */
const fvm_detail::string Background("avm2OpaqueBackground"); /* RGB number or null. */


/* EN: Read the private field of a native display object.
 * RU: Прочитать внутреннее свойство нативного объекта сцены. */
inline FVM_Value value(FVM_Object &data, const fvm_detail::string &key)
{
    const fvm_movieclip_storage::Properties::const_iterator field = data.properties.find(key);
    return field == data.properties.end() ? fvm_movieclip_storage::object(0) : field->second;
}


/* [GC:] EN: Read the stable rectangle captured by the AS3 setter. No getters are called.
 * RU: Прочитать сохранённый сеттером AS3 прямоугольник без вызова геттеров. */
inline bool rectangle(FVM_Object &data, double *out)
{
    const FVM_Value record = value(data, Scroll);
    if (record.type != FVM_VALUE_OBJECT)
    {
        return false;
    }
    static const fvm_detail::string fields[] = {"x", "y", "width", "height"};
    for (unsigned int i = 0; i < sizeof(fields) / sizeof(*fields); ++i)
    {
        const fvm_movieclip_storage::Properties::const_iterator field = record.object->properties.find(fields[i]);
        if (field == record.object->properties.end() || field->second.type != FVM_VALUE_NUMBER)
        {
            return false;
        }
        out[i] = field->second.number;
    }
    return true;
}
}


/* [GC:] EN: Test a world-space point against a clip's private presentation area.
 * RU: Проверить мировую точку по внутренней области показа клипа. */
FVM_Result fvm_movieclip_viewport_hit(FVM_Context *, FVM_Object *, FVM_Object *, double, double, bool &, bool spatial = false);
#endif
