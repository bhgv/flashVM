/* Copyright (c) 2026 bhgv
 * EN: Map exact built-in Vector type parameters to native specialization IDs.
 * RU: Сопоставлять точные параметры Vector нативным идентификаторам.
 */
#include "vector_types.hpp"

namespace fvm_avm2
{
namespace
{
/* EN: Pair one Vector class and its exact element binding.
 * RU: Связать класс Vector с точным типом его элементов. */
struct Specialization
{
    GlobalNative id; /* Canonical class token. */
    Type type; /* Exact Vector type. */
    GlobalNative argument; /* Element class or NoNative for the wildcard. */
    Type element; /* Coercion applied on writes. */
    const char *name; /* Qualified reflection name. */
};


/* EN: Static TypeName and dynamic applytype share this finite set. Do not
 * collapse unsupported element classes or deeper vectors into Object.
 * RU: У TypeName и applytype один конечный набор типов. Не подменять
 * неподдерживаемые классы элементов и более глубокие векторы на Object. */
const Specialization specializations[] = {
    {NativeVectorInt, VectorIntType, NativeInt, IntType,
        "__AS3__.vec::Vector.<int>"},
    {NativeVectorUInt, VectorUIntType, NativeUInt, UIntType,
        "__AS3__.vec::Vector.<uint>"},
    {NativeVectorNumber, VectorNumberType, NativeNumber, NumberType,
        "__AS3__.vec::Vector.<Number>"},
    {NativeVectorAny, VectorAnyType, NoNative, AnyType,
        "__AS3__.vec::Vector.<*>"},
    {NativeVectorObject, VectorObjectType, NativeObject, ObjectType,
        "__AS3__.vec::Vector.<Object>"},
    {NativeVectorSpatial, VectorSpatialType, NativeVector3D, Vector3DType,
        "__AS3__.vec::Vector.<flash.geom::Vector3D>"},
    {NativeVectorNestedInt, VectorNestedIntType, NativeVectorInt, VectorIntType,
        "__AS3__.vec::Vector.<__AS3__.vec::Vector.<int>>"},
    {NativeVectorNestedUInt, VectorNestedUIntType, NativeVectorUInt, VectorUIntType,
        "__AS3__.vec::Vector.<__AS3__.vec::Vector.<uint>>"},
    {NativeVectorNestedNumber, VectorNestedNumberType, NativeVectorNumber, VectorNumberType,
        "__AS3__.vec::Vector.<__AS3__.vec::Vector.<Number>>"},
    {NativeVectorNestedAny, VectorNestedAnyType, NativeVectorAny, VectorAnyType,
        "__AS3__.vec::Vector.<__AS3__.vec::Vector.<*>>"},
    {NativeVectorNestedObject, VectorNestedObjectType, NativeVectorObject, VectorObjectType,
        "__AS3__.vec::Vector.<__AS3__.vec::Vector.<Object>>"},
    {NativeVectorNestedSpatial, VectorNestedSpatialType, NativeVectorSpatial, VectorSpatialType,
        "__AS3__.vec::Vector.<__AS3__.vec::Vector.<flash.geom::Vector3D>>"},
    {NativeVectorGraphicsData, VectorGraphicsDataType, NativeIGraphicsData, IGraphicsDataType,
        "__AS3__.vec::Vector.<flash.display::IGraphicsData>"},
    {NativeVectorGraphicsPath, VectorGraphicsPathType, NativeIGraphicsPath, IGraphicsPathType,
        "__AS3__.vec::Vector.<flash.display::IGraphicsPath>"},
    {NativeVectorGraphicsFill, VectorGraphicsFillType, NativeIGraphicsFill, IGraphicsFillType,
        "__AS3__.vec::Vector.<flash.display::IGraphicsFill>"},
    {NativeVectorGraphicsStroke, VectorGraphicsStrokeType, NativeIGraphicsStroke, IGraphicsStrokeType,
        "__AS3__.vec::Vector.<flash.display::IGraphicsStroke>"},
    {NativeVectorContentElement, VectorContentElementType, NativeContentElement, ContentElementType,
        "__AS3__.vec::Vector.<flash.text.engine::ContentElement>"},
    {NativeVectorTabStop, VectorTabStopType, NativeTabStop, TabStopType,
        "__AS3__.vec::Vector.<flash.text.engine::TabStop>"},
    {NativeVectorString, VectorStringType, NativeString, StringType,
        "__AS3__.vec::Vector.<String>"},
    {NativeVectorNestedString, VectorNestedStringType, NativeVectorString, VectorStringType,
        "__AS3__.vec::Vector.<__AS3__.vec::Vector.<String>>"},
    {NativeVectorBitmapData, VectorBitmapDataType, NativeBitmapData, BitmapDataType,
        "__AS3__.vec::Vector.<flash.display::BitmapData>"},
    {NativeVectorStageVideo, VectorStageVideoType, NativeStageVideo, StageVideoType,
        "__AS3__.vec::Vector.<flash.media::StageVideo>"},
    {NativeVectorStage3D, VectorStage3DType, NativeStage3D, Stage3DType,
        "__AS3__.vec::Vector.<flash.display::Stage3D>"},
    {NativeVectorStandardWorker, VectorStandardWorkerType, NativeStandardWorker, StandardWorkerType,
        "__AS3__.vec::Vector.<flash.system::Worker>"}
};
const size_t count = sizeof(specializations) / sizeof(*specializations); /* Number of concrete types. */


/* EN: Skip unrelated built-ins on the ordinary class lookup path.
 * RU: Пропускать посторонние встроенные типы при обычном поиске класса. */
const Specialization *specialization(GlobalNative id)
{
    if ((id < NativeVectorInt || id > NativeVectorSpatial) &&
        (id < NativeVectorNestedInt || id > NativeVectorNestedSpatial) &&
        (id < NativeVectorGraphicsData || id > NativeVectorGraphicsFill) &&
        id != NativeVectorGraphicsStroke && id != NativeVectorContentElement && id != NativeVectorTabStop &&
        id != NativeVectorString && id != NativeVectorNestedString && id != NativeVectorBitmapData &&
        id != NativeVectorStageVideo && id != NativeVectorStage3D && id != NativeVectorStandardWorker)
    {
        return 0;
    }
    for (size_t i = 0; i < count; ++i)
    {
        if (specializations[i].id == id)
        {
            return &specializations[i];
        }
    }
    return 0;
}


/* EN: Locate the descriptor shared by coercion and reflection.
 * RU: Найти общий дескриптор для приведения и рефлексии. */
const Specialization *specialization(Type type)
{
    for (size_t i = 0; i < count; ++i)
    {
        if (specializations[i].type == type)
        {
            return &specializations[i];
        }
    }
    return 0;
}


/* EN: Bind ordinary arguments first, then already resolved TypeNames. The
 * second pass handles forward references without walking untrusted chains.
 * RU: Сначала связать обычные аргументы, затем уже разрешённые TypeName.
 * Второй проход обрабатывает ссылки вперёд без обхода недоверенных цепочек. */
void bind_level(Names &names, bool nested)
{
    for (size_t i = 1; i < names.values.size(); ++i)
    {
        Name &name = names.values[i];
        if (!name.generic_base)
        {
            continue;
        }
        const Name &base = names.values[name.generic_base];
        const Name &element = names.values[name.generic_argument];
        if (base.native != NativeVector || !base.qualified || base.xml_attribute ||
            nested != (element.generic_base != 0) ||
            (name.generic_argument && (!element.builtin_type || (!nested && !element.qualified))))
        {
            continue;
        }
        const GlobalNative id = vector_class(element.native, !name.generic_argument);
        if (id != NoNative)
        {
            name.native = id;
            name.type = vector_type(id);
            name.builtin_type = true;
        }
    }
}
}


/* EN/RU: See vector_types.hpp. / См. vector_types.hpp. */
GlobalNative vector_class(GlobalNative element, bool wildcard)
{
    if (!wildcard && element == NoNative)
    {
        return NoNative;
    }
    const GlobalNative argument = wildcard ? NoNative : element;
    for (size_t i = 0; i < count; ++i)
    {
        if (specializations[i].argument == argument)
        {
            return specializations[i].id;
        }
    }
    return NoNative;
}


/* EN/RU: See vector_types.hpp. / См. vector_types.hpp. */
Type vector_type(GlobalNative id)
{
    const Specialization *entry = specialization(id);
    return entry ? entry->type : AnyType;
}


/* EN/RU: See vector_types.hpp. / См. vector_types.hpp. */
const char *vector_class_name(GlobalNative id)
{
    const Specialization *entry = specialization(id);
    return entry ? entry->name : 0;
}


/* EN/RU: See vector_types.hpp. / См. vector_types.hpp. */
GlobalNative vector_class_for_type(Type type)
{
    const Specialization *entry = specialization(type);
    return entry ? entry->id : NoNative;
}


/* EN/RU: See vector_types.hpp. / См. vector_types.hpp. */
Type vector_element_type(Type vector)
{
    const Specialization *entry = specialization(vector);
    return entry ? entry->element : AnyType;
}


/* EN/RU: See vector_types.hpp. / См. vector_types.hpp. */
bool vector_class_id(GlobalNative id)
{
    return id == NativeVector || specialization(id) != 0;
}


/* EN/RU: See vector_types.hpp. / См. vector_types.hpp. */
void bind_vector_names(Names &names)
{
    bind_level(names, false);
    bind_level(names, true);
}
}
