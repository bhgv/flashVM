/* Copyright (c) 2027 bhgv
 * [GC:] EN: Borrow native AVM2 Vector3D and Matrix3D objects for one FRE callback.
 * Validate the shape and stage numeric operations before publishing results.
 * RU: Заимствовать нативные объекты Vector3D и Matrix3D AVM2 для одного вызова FRE.
 * Проверять структуру и вычислять результат до публикации изменений.
 */
#include "../avm2/vector3d.hpp"
#include "../avm2/matrix3d.hpp"
#include "../avm2/abc_ids.h"
#include "../core/scene_numeric.hpp"
#include "flashvm/scene3d.h"

namespace fvm_fre
{
using fvm_avm2::Vector3DData;
enum { SpatialCount = 4 }; /* Private xyzw slots / Закрытые слоты xyzw. */
static const char *const SpatialKeys[] = {"x","y","z","w"}; /* Public names / Открытые имена. */


/* [GC:] EN/RU: See fre_geometry.hpp. / См. fre_geometry.hpp. */
bool spatial_argument(FVM_Context *owner, const FVM_Value &value)
{
    const bool matrix = owner && fvm_avm2::matrix3d_value(owner,value);
    const FVM_Object *v = matrix ? value.object : owner ? fvm_avm2::vector3d_value(owner,value) : 0;
    if (!v || value.metatable || v->metatable || v->prototype ||
        v->callable.callback || v->callable.cfunction || v->invocable.callback || v->constructable.callback ||
        v->script_body.callback || !v->methods.empty() || !v->metamethods.empty() || !v->properties.empty() ||
        !v->accessors.empty() || !v->watchers.empty() || !v->attributes.empty())
    {
        return false;
    }
    if (matrix)
    {
        return v->indexed.empty();
    }
    if (v->resource || v->release_resource || v->indexed.size() != SpatialCount)
    {
        return false;
    }
    for (unsigned i = 0; i < SpatialCount; ++i)
    {
        const FVM_Value *slot = v->indexed.get(i);
        if (!slot || slot->type != FVM_VALUE_NUMBER || slot->metatable)
        {
            return false;
        }
    }
    return true;
}


/* [GC:] EN: Reserve four coordinates, the result token and the root in frame
 * before allocating a copy of data for out. Charge the active work scope.
 * RU: Резервировать в frame четыре координаты, токен и корень до создания
 * копии data для out. Учесть работу в действующей области work. */
static FREResult store_spatial(Frame &frame, FVM_ExecutionWorkScope &work, const Vector3DData &data, FREObject *out)
{
    if (!out)
    {
        return FRE_OK;
    }
    if (frame.available < (SpatialCount + 2U)*sizeof(FVM_Value))
    {
        return FRE_INSUFFICIENT_MEMORY;
    }
    FVM_Value value;
    FVM_Result status = work.step(SpatialCount);
    if (status == FVM_OK)
    {
        status = fvm_avm2::new_vector3d_value(frame.owner,data,value);
    }
    if (status != FVM_OK)
    {
        return fvm_fre_collections::result(status);
    }
    FVM_ObjectRootScope root(frame.owner,value.object);
    const FREResult result = frame.store(value,out,true);
    if (result == FRE_OK)
    {
        frame.available -= SpatialCount*sizeof(FVM_Value);
    }
    return result;
}


#include "fre_matrix3d.inc"


/* [GC:] EN: Resolve argc coordinate tokens in frame, zero missing axes,
 * then return a new vector in out under the caller's work limit.
 * RU: Прочитать argc токенов координат из frame, обнулить пропуски и
 * вернуть в out новый вектор с учётом ограничения work. */
static FREResult construct_spatial(Frame &frame, FVM_ExecutionWorkScope &work,
    uint32_t argc, FREObject *argv, FREObject *out)
{
    double values[SpatialCount] = {0};
    if (argc > SpatialCount)
    {
        return FRE_INVALID_ARGUMENT;
    }
    const FREResult status = matrix_numbers(frame,argc,argv,values);
    if (status != FRE_OK)
    {
        return status;
    }
    const Vector3DData data = {values[0],values[1],values[2],values[3]};
    return store_spatial(frame,work,data,out);
}


/* EN: Read key into out or set one existing coordinate of vector from an
 * optional token in frame. Derived lengths never become writable fields.
 * RU: Прочитать key в out либо изменить существующую координату vector
 * по токену из frame. Вычисляемые длины остаются только для чтения. */
static FREResult spatial_property(Frame &frame, FVM_Object &vector, const FVM_Value &key,
    FREObject *input, FREObject *out)
{
    FVM_Value value;
    if (fvm_avm2::read_vector3d(vector,key,value) != FVM_OK)
    {
        return FRE_NO_SUCH_NAME;
    }
    if (!input)
    {
        return frame.store(value,out);
    }
    for (unsigned i = 0; i < SpatialCount; ++i)
    {
        if (!std::strcmp(key.string,SpatialKeys[i]))
        {
            double number = 0;
            const FREResult status = matrix_numbers(frame,1,input,&number);
            if (status == FRE_OK)
            {
                fvm_value_number(&vector.indexed[i],number);
            }
            return status;
        }
    }
    return FRE_READ_ONLY;
}


/* [GC:] EN/RU: See fre_geometry.hpp. / См. fre_geometry.hpp. */
FREResult spatial_member(Frame &frame, FVM_Object &vector, const char *name, bool property,
    uint32_t argc, FREObject *argv, FREObject *out)
{
    FVM_ExecutionWorkScope work(frame.owner);
    if (work.step() != FVM_OK)
    {
        return FRE_ILLEGAL_STATE;
    }
    if (vector.resource_kind == FVM_RESOURCE_AVM2_MATRIX3D)
    {
        return matrix3d_member(frame,work,vector,name,property,argc,argv,out);
    }
    FVM_Value key, result;
    fvm_value_string(&key,name);
    if (property)
    {
        return spatial_property(frame,vector,key,argv,out);
    }
    const FVM_Result signature = fvm_avm2::vector3d_signature(key,argc);
    if (signature != FVM_OK)
    {
        return signature == FVM_NOT_FOUND ? FRE_NO_SUCH_NAME : FRE_INVALID_ARGUMENT;
    }
    Vector3DData a = fvm_avm2::vector3d_snapshot(vector);
    Vector3DData b = {0,0,0,0};
    double scalar = 0;
    bool all = false;
    const bool scale = !std::strcmp(name,"scaleBy");
    const bool approximate = !std::strcmp(name,"nearEquals");
    if (argc && !scale)
    {
        const FVM_Value *other = frame.find(argv[0]);
        if (!other || !fvm_avm2::vector3d_value(frame.owner,*other) || !spatial_argument(frame.owner,*other))
        {
            return other ? FRE_TYPE_MISMATCH : FRE_INVALID_OBJECT;
        }
        b = fvm_avm2::vector3d_snapshot(*other->object);
    }
    if (scale || approximate)
    {
        const FREResult status = matrix_numbers(frame,1,argv+(approximate ? 1 : 0),&scalar);
        if (status != FRE_OK)
        {
            return status;
        }
    }
    if (argc == (approximate ? 3U : 2U))
    {
        const FVM_Value *flag = frame.find(argv[argc-1]);
        if (!flag || flag->metatable || flag->type != FVM_VALUE_BOOLEAN)
        {
            return flag ? FRE_TYPE_MISMATCH : FRE_INVALID_OBJECT;
        }
        all = flag->boolean != 0;
    }
    const fvm_avm2::Vector3DResult action = fvm_avm2::vector3d_evaluate(key,a,b,scalar,all,result);
    if (action == fvm_avm2::Vector3DFresh)
    {
        return store_spatial(frame,work,a,out);
    }
    if (out && result.type == FVM_VALUE_UNDEFINED)
    {
        *out = 0;
    }
    else if (out)
    {
        const FREResult status = frame.store(result,out);
        if (status != FRE_OK)
        {
            return status;
        }
    }
    if (action == fvm_avm2::Vector3DUpdate)
    {
        /* EN: Only existing slots, with no allocation after the result.
         * RU: Только существующие слоты, без выделений после результата. */
        fvm_value_number(&vector.indexed[0],a.x);
        fvm_value_number(&vector.indexed[1],a.y);
        fvm_value_number(&vector.indexed[2],a.z);
    }
    return FRE_OK;
}
}
