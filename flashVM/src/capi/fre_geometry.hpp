/* Copyright (c) 2027 bhgv
 * [GC:] EN: Trusted coordinate records in local FRE callbacks.
 * RU: Доверенные записи координат в локальных вызовах FRE.
 */
#ifndef FVM_FRE_GEOMETRY_HPP
#define FVM_FRE_GEOMETRY_HPP
#include "../core/runtime.hpp"
#include "../standard/color_transform_state.hpp"
#include "flashvm/fre_values.h"
#include <cfloat>
#include <cstring>

class FVM_ExecutionWorkScope;

namespace fvm_fre
{
struct Frame;


/* [GC:] EN: Borrow the installed class after verifying both prototype
 * links and its expected native constructor. See fre_construct.cpp.
 * RU: Заимствовать установленный класс после сверки конструктора
 * и обеих ссылок прототипа. См. fre_construct.cpp. */
FVM_Object *geometry_class(Frame &frame, const char *name, int kind, unsigned long callback);



/* [GC:] EN: Publish two or four trusted numeric coordinates as a new
 * local Point or Rectangle. Validate the installed class and reserve
 * all field and root cells before allocation. Leave out unchanged on error.
 * RU: Выдать две или четыре проверенные координаты новым локальным Point
 * или Rectangle. Проверить класс и бюджет полей и корней до выделения.
 * При ошибке оставить out без изменений. */
FREResult store_geometry(Frame &frame, FVM_ExecutionWorkScope &work, bool rectangle,
    const FVM_Value *numbers, FREObject *out);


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


/* [GC:] EN: Validate a local Vector3D or Matrix3D and its private storage.
 * RU: Проверить локальный токен Vector3D или Matrix3D и закрытые данные. */
bool spatial_argument(FVM_Context *owner, const FVM_Value &value);


/* [GC:] EN: Read or change a property or run a numeric method by name on vector.
 * Resolve argc tokens in frame, reserving optional out before any mutation.
 * RU: Прочитать или изменить свойство либо вызвать числовой метод vector
 * по имени. Разрешить argc токенов в frame и подготовить out до записи. */
FREResult spatial_member(Frame &frame, FVM_Object &vector, const char *name, bool property,
    uint32_t argc, FREObject *argv, FREObject *out);


/* [GC:] EN: Admit only an owner-local typed AVM2 Matrix. Coefficient
 * access validates its six numeric slots separately on each operation.
 * RU: Принимать только локальную типизированную матрицу AVM2. При каждом
 * обращении отдельно проверять шесть числовых слотов. */
inline bool matrix_argument(FVM_Context *owner, const FVM_Value &value)
{
    if (!owner || value.type != FVM_VALUE_OBJECT || !value.object || value.object->owner != owner || value.metatable)
    {
        return false;
    }
    const FVM_Object &object = *value.object;
    return object.resource_kind == FVM_RESOURCE_AVM2_MATRIX && !object.metatable && !object.prototype &&
        !object.resource && !object.release_resource && !object.callable.callback && !object.callable.cfunction &&
        !object.invocable.callback && !object.constructable.callback && !object.script_body.callback &&
        object.metamethods.empty();
}


/* [GC:] EN: Accept only an owner-local color instance with intact private
 * numeric state. Never treat its private channels as coordinate properties.
 * RU: Принимать только локальный объект с целым закрытым состоянием цвета.
 * Не выдавать его внутренние каналы за обычные поля координат. */
inline bool color_argument(FVM_Context *owner, const FVM_Value &value)
{
    double channels[8];
    return owner && value.type == FVM_VALUE_OBJECT && value.object && !value.object->metatable &&
        value.object->resource_kind == FVM_RESOURCE_COLOR_TRANSFORM &&
        fvm_color_transform_values(owner, value.object, channels);
}


/* [GC:] EN: Borrow only an installed ColorTransform prototype with an
 * unshadowed name. Check the exact native descriptor separately.
 * RU: Заимствовать только установленный прототип ColorTransform, если
 * имя не затенено. Сверить встроенный дескриптор отдельно. */
inline const FVM_Object *color_prototype(Frame &frame, const FVM_Object &object, const char *name)
{
    const FVM_Object *base = object.prototype;
    if (!base || object.properties.get(name) || object.watchers.get_entry(name) ||
        object.accessors.get_entry(name) || object.methods.find(name) != object.methods.end() ||
        base->properties.get(name) || base->watchers.get_entry(name))
    {
        return 0;
    }
    const FVM_Object *klass = geometry_class(frame, "flash.geom.ColorTransform",
        FVM_RESOURCE_COLOR_TRANSFORM_CLASS, 1300U);
    return klass && klass->properties.get("prototype")->object == base ? base : 0;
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
