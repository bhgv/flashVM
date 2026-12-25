/* Copyright (c) 2026 bhgv
 * [GC:] EN: Expose authored class names, inheritance and visible definitions to AS3.
 * RU: Предоставить AS3 имена авторских классов, наследование и видимые определения.
 */
#include "native_library.hpp"
#include "global_functions.hpp"
#include "slot_records.hpp"
#include "payload_events.hpp"
#include "display_options.hpp"
#include "reflection.hpp"
#include "library_values.hpp"
#include "runtime_globals.hpp"
#include "activation.hpp"
#include "bound_method.hpp"
#include "builtin_names.hpp"
#include "host_bindings.hpp"
#include "filters.hpp"
#include "instance.hpp"
#include "loader.hpp"
#include "loader_state.hpp"
#include "scalar_classes.hpp"
#include "vector_value.hpp"
#include "../core/numeric_constants.h"
#include "../core/value_vector_root_scope.hpp"
#include "../standard/movieclip_storage.hpp"
#include "flashvm/exception.h"
#include <cmath>
#include <cstring>

namespace fvm_avm2
{
namespace
{
using namespace fvm_movieclip_storage;

const unsigned int DefinitionMissing = 1065; /* Definition is absent from the domain. */
const char *const Utilities[] = {"getDefinitionByName", "getQualifiedClassName", "getQualifiedSuperclassName"};
    /* Indexed by the contiguous NativeGetDefinitionByName family. */


/* EN: Describe a native class used by reflection, including its nearest supported base.
 * RU: Описать нативный класс для рефлексии с ближайшей поддерживаемой базой. */
struct NativeName
{
    GlobalNative id;    /* Class token identity. */
    const char *name;   /* Qualified ActionScript spelling. */
    GlobalNative base;  /* Direct base, or NoNative for Object. */
};

const NativeName Names[] = {
    {NativeObject, "Object", NoNative}, {NativeArray, "Array", NativeObject},
    {NativeMath, "Math", NativeObject},
    {NativeFunction, "Function", NativeObject}, {NativeClass, "Class", NativeObject},
    {NativeDate, "Date", NativeObject},
    {NativeRegExp, "RegExp", NativeObject}, {NativeNumber, "Number", NativeObject},
    {NativeXml, "XML", NativeObject}, {NativeXmlList, "XMLList", NativeObject},
    {NativeInt, "int", NativeObject}, {NativeUInt, "uint", NativeObject},
    {NativeString, "String", NativeObject}, {NativeBoolean, "Boolean", NativeObject},
    {NativeBitmapData, "flash.display::BitmapData", NativeObject},
    {NativeBitmapFilter, "flash.filters::BitmapFilter", NativeObject},
    {NativeBlurFilter, "flash.filters::BlurFilter", NativeBitmapFilter},
    {NativeColorMatrixFilter, "flash.filters::ColorMatrixFilter", NativeBitmapFilter},
    {NativeDropShadowFilter, "flash.filters::DropShadowFilter", NativeBitmapFilter},
    {NativeGlowFilter, "flash.filters::GlowFilter", NativeBitmapFilter},
    {NativeBevelFilter, "flash.filters::BevelFilter", NativeBitmapFilter},
    {NativeGradientGlowFilter, "flash.filters::GradientGlowFilter", NativeBitmapFilter},
    {NativeGradientBevelFilter, "flash.filters::GradientBevelFilter", NativeBitmapFilter},
    {NativeConvolutionFilter, "flash.filters::ConvolutionFilter", NativeBitmapFilter},
    {NativeDisplacementMapFilter, "flash.filters::DisplacementMapFilter", NativeBitmapFilter},
    {NativeBitmapFilterQuality, "flash.filters::BitmapFilterQuality", NativeObject},
    {NativeBitmapFilterType, "flash.filters::BitmapFilterType", NativeObject},
    {NativeDisplacementMapFilterMode, "flash.filters::DisplacementMapFilterMode", NativeObject},
    {NativeBitmap, "flash.display::Bitmap", NativeDisplayObject},
    {NativeShape, "flash.display::Shape", NativeDisplayObject},
    {NativeEventDispatcher, "flash.events::EventDispatcher", NativeObject},
    {NativeIEventDispatcher, "flash.events::IEventDispatcher", NoNative},
    {NativeURLVariables, "flash.net::URLVariables", NativeObject},
    {NativeEventPhase, "flash.events::EventPhase", NativeObject},
    {NativeDisplayObject, "flash.display::DisplayObject", NativeEventDispatcher},
    {NativeInteractiveObject, "flash.display::InteractiveObject", NativeDisplayObject},
    {NativeDisplayContainer, "flash.display::DisplayObjectContainer", NativeInteractiveObject},
    {NativeSprite, "flash.display::Sprite", NativeDisplayContainer},
    {NativeMovieClip, "flash.display::MovieClip", NativeSprite},
    {NativeSimpleButton, "flash.display::SimpleButton", NativeInteractiveObject},
    {NativeStage, "flash.display::Stage", NativeDisplayContainer},
    {NativeLoader, "flash.display::Loader", NativeDisplayContainer},
    {NativeLoaderInfo, "flash.display::LoaderInfo", NativeEventDispatcher},
    {NativeGraphics, "flash.display::Graphics", NativeObject},
    {NativeGradientType, "flash.display::GradientType", NativeObject},
    {NativeInterpolationMethod, "flash.display::InterpolationMethod", NativeObject},
    {NativeSpreadMethod, "flash.display::SpreadMethod", NativeObject},
    {NativePixelSnapping, "flash.display::PixelSnapping", NativeObject},
    {NativeTextField, "flash.text::TextField", NativeInteractiveObject},
    {NativeTextFormat, "flash.text::TextFormat", NativeObject},
    {NativeTextFieldAutoSize, "flash.text::TextFieldAutoSize", NativeObject},
    {NativeTextFieldType, "flash.text::TextFieldType", NativeObject},
    {NativeTextFormatAlign, "flash.text::TextFormatAlign", NativeObject},
    {NativeFontStyle, "flash.text::FontStyle", NativeObject},
    {NativeFontType, "flash.text::FontType", NativeObject},
    {NativeFont, "flash.text::Font", NativeObject},
    {NativeByteArray, "flash.utils::ByteArray", NativeObject},
    {NativeVector, "__AS3__.vec::Vector", NativeObject},
    {NativeVectorInt, "__AS3__.vec::Vector.<int>", NativeObject},
    {NativeVectorUInt, "__AS3__.vec::Vector.<uint>", NativeObject},
    {NativeVectorNumber, "__AS3__.vec::Vector.<Number>", NativeObject},
    {NativeVectorAny, "__AS3__.vec::Vector.<*>", NativeObject},
    {NativeVectorObject, "__AS3__.vec::Vector.<Object>", NativeObject},
    {NativeVectorSpatial, "__AS3__.vec::Vector.<flash.geom::Vector3D>", NativeObject},
    {NativeEndian, "flash.utils::Endian", NativeObject},
    {NativeObjectEncoding, "flash.net::ObjectEncoding", NativeObject},
    {NativePoint, "flash.geom::Point", NativeObject},
    {NativeRectangle, "flash.geom::Rectangle", NativeObject},
    {NativeMatrix, "flash.geom::Matrix", NativeObject},
    {NativeUtils3D, "flash.geom::Utils3D", NativeObject},
    {NativeVector3D, "flash.geom::Vector3D", NativeObject},
    {NativeProjection, "flash.geom::PerspectiveProjection", NativeObject},
    {NativeMatrix3D, "flash.geom::Matrix3D", NativeObject},
    {NativeColorTransform, "flash.geom::ColorTransform", NativeObject},
    {NativeTransform, "flash.geom::Transform", NativeObject},
    {NativeChannel, "flashvm::Channel", NativeObject},
    {NativeMutex, "flashvm::Mutex", NativeObject},
    {NativeTable, "flashvm::Table", NativeObject},
    {NativeRef, "flashvm::Ref", NativeObject},
    {NativeAsync, "flashvm::Async", NativeObject},
    {NativeTask, "flashvm::Task", NativeObject},
    {NativeTaskResult, "flashvm::TaskResult", NativeObject},
    {NativeEvent, "flash.events::Event", NativeObject},
    {NativeKeyboardEvent, "flash.events::KeyboardEvent", NativeEvent},
    {NativeMouseEvent, "flash.events::MouseEvent", NativeEvent},
    {NativeFocusEvent, "flash.events::FocusEvent", NativeEvent},
    {NativeTimer, "flash.utils::Timer", NativeEventDispatcher},
    {NativeTimerEvent, "flash.events::TimerEvent", NativeEvent}
}; /* Names shared by instance and superclass queries. */


/* EN: Read a supported native identity, preferring concrete display and event types.
 * RU: Прочитать нативный тип, предпочитая конкретный узел сцены или подкласс события. */
GlobalNative native_type(FVM_Context *context, const FVM_Value &value)
{
    switch (value.type)
    {
    case FVM_VALUE_STRING:
        return NativeString;
    case FVM_VALUE_BOOLEAN:
        return NativeBoolean;
    case FVM_VALUE_NUMBER:
        if (value.number >= FVM_INT32_MIN_NUMBER && value.number <= FVM_UINT32_MAX_NUMBER &&
            std::floor(value.number) == value.number)
        {
            return value.number <= FVM_INT32_MAX_NUMBER ? NativeInt : NativeUInt;
        }
        return NativeNumber;
    case FVM_VALUE_OBJECT:
    {
        const GlobalNative id = builtin_class_id(context, value);
        if (id != NoNative)
        {
            return id;
        }
        if (value.object && value.object->owner == context)
        {
            const GlobalNative extension = installed_extension_class(context, value.object);
            if (extension != NoNative)
            {
                return extension;
            }
            const Type types[] = {ChannelType, MutexType, TableType, RefType, TaskType, TaskResultType};
            const GlobalNative classes[] = {NativeChannel, NativeMutex, NativeTable, NativeRef, NativeTask, NativeTaskResult};
            for (size_t i = 0; i < sizeof(types) / sizeof(*types); ++i)
            {
                if (native_instance(context, types[i], value))
                {
                    return classes[i];
                }
            }
            if (extension_async_namespace(context, value.object))
            {
                return NativeAsync;
            }
        }
        if (value.object && value.object->owner == context)
        {
            const GlobalNative error = error_value_id(*value.object);
            if (error != NoNative)
            {
                return error;
            }
        }
        if (value.object && value.object->owner == context)
        {
            const GlobalNative event = payload_event_id(*value.object);
            if (event != NoNative)
            {
                return event;
            }
        }
        if (const VectorValue *vector = vector_value(context, value))
        {
            return vector_class(vector->type == VectorIntType ? NativeInt :
                vector->type == VectorUIntType ? NativeUInt :
                vector->type == VectorSpatialType ? NativeVector3D :
                vector->type == VectorNumberType ? NativeNumber : NativeObject,
                vector->type == VectorAnyType);
        }
        const GlobalNative library = library_value_id(context, value);
        if (library != NoNative)
        {
            return library;
        }
        const GlobalNative record = record_value_id(context, value);
        if (record != NoNative)
        {
            return record;
        }
        const GlobalNative filter = filter_value_id(context, value);
        if (filter != NoNative)
        {
            return filter;
        }
        if (value.object && value.object->resource_kind == FVM_RESOURCE_ARRAY)
        {
            return NativeArray;
        }
        const GlobalNative ids[] = {NativeFunction, NativeDate, NativeRegExp, NativeXml, NativeXmlList, NativeBitmapData,
            NativeBitmap, NativeShape, NativeMovieClip, NativeSprite, NativeStage, NativeLoader, NativeTextField,
            NativeSimpleButton, NativeFont,
            NativeTextFormat, NativeByteArray, NativePoint, NativeRectangle, NativeMatrix, NativeVector3D, NativeMatrix3D,
            NativeProjection, NativeKeyboardEvent,
            NativeMouseEvent, NativeFocusEvent, NativeTimerEvent, NativeTimer, NativeEvent, NativeLoaderInfo, NativeEventDispatcher,
            NativeColorTransform, NativeTransform, NativeURLVariables};
        for (size_t i = 0; i < sizeof(ids) / sizeof(*ids); ++i)
        {
            if (loader_instance(context, core_class_type(ids[i]), value))
            {
                return ids[i];
            }
        }
        return NativeObject;
    }
    default:
        return NoNative;
    }
}


/* EN: Report the requested name for id, or a null superclass at the root.
 * RU: Вернуть имя id либо null для родителя корневого класса. */
FVM_Result native_name(GlobalNative id, bool super, FVM_Value &out)
{
    if (const char *name = library_class_name(id))
    {
        return super ? native_name(library_base(id), false, out) : fvm_value_string(&out, name);
    }
    if (const char *name = error_class_name(id))
    {
        return super ? native_name(id == NativeEOFError ? NativeIOError :
            id == NativeError ? NativeObject : NativeError, false, out) : fvm_value_string(&out, name);
    }
    if (const char *name = payload_event_name(id))
    {
        return super ? native_name(payload_event_parent(id), false, out) : fvm_value_string(&out, name);
    }
    if (const char *name = record_class_name(id))
    {
        return super && id == NativeContextMenuItem ? native_name(NativeEventDispatcher, false, out) :
            fvm_value_string(&out, super ? "Object" : name);
    }
    if (const char *name = option_class_name(id))
    {
        return fvm_value_string(&out, super ? "Object" : name);
    }
    for (size_t i = 0; i < sizeof(Names) / sizeof(*Names); ++i)
    {
        if (Names[i].id == id)
        {
            return super ? native_name(Names[i].base, false, out) : fvm_value_string(&out, Names[i].name);
        }
    }
    out = object(0);
    return FVM_OK;
}


/* [GC:] EN: Return the authored class's managed package::name spelling.
 * RU: Вернуть управляемое имя авторского класса в форме пакет::имя. */
FVM_Result authored_name(FVM_Context *context, const Class &klass, FVM_Value &out)
{
    const size_t prefix = fvm_value_string_size(&klass.package);
    if (!prefix)
    {
        out = klass.name;
        return fvm_native_result(context, FVM_OK, &out);
    }
    const size_t local = fvm_value_string_size(&klass.name);
    fvm_detail::vector<char> name(prefix + 2 + local);
    std::memcpy(name.begin(), klass.package.string, prefix);
    std::memcpy(name.begin() + prefix, "::", 2);
    std::memcpy(name.begin() + prefix + 2, klass.name.string, local);
    return fvm_native_result(context, fvm_value_string_bytes(&out, name.begin(), name.size()), &out);
}


/* EN: Split a rooted definition name at its last dot or double colon.
 * RU: Разделить удерживаемое имя по последней точке или двойному двоеточию. */
void split(const FVM_Value &name, FVM_Value &package, FVM_Value &local)
{
    const size_t length = fvm_value_string_size(&name);
    size_t prefix = 0, begin = 0;
    for (size_t i = 0; i < length; ++i)
    {
        if (name.string[i] == ':' && i + 1 < length && name.string[i + 1] == ':')
        {
            prefix = i;
            begin = i + 2;
            break;
        }
        if (name.string[i] == '.')
        {
            prefix = i;
            begin = i + 1;
        }
    }
    fvm_value_string_bytes(&package, name.string, prefix);
    fvm_value_string_bytes(&local, name.string + begin, length - begin);
}


/* [GC:] EN: Raise ReferenceError 1065 for the unresolved rooted name. The
 * diagnostic takes the same local spelling as the definition lookup.
 * RU: Поднять ReferenceError 1065 для удерживаемого неразрешённого имени.
 * Диагностика использует то же короткое имя, по которому выполнялся поиск. */
FVM_Result missing_definition(FVM_Context *context, const FVM_Value &name)
{
    const char prefix[] = "Error #1065: Variable ";
    const char suffix[] = " is not defined.";
    const size_t prefix_size = sizeof(prefix) - 1;
    const size_t suffix_size = sizeof(suffix) - 1;
    FVM_Value package, local;
    split(name, package, local);
    const size_t length = fvm_value_string_size(&local);
    if (length > static_cast<size_t>(-1) - prefix_size - suffix_size)
    {
        return FVM_OUT_OF_MEMORY;
    }
    fvm_detail::vector<char> message(prefix_size + length + suffix_size);
    std::memcpy(message.begin(), prefix, prefix_size);
    std::memcpy(message.begin() + prefix_size, local.string, length);
    std::memcpy(message.begin() + prefix_size + length, suffix, suffix_size);
    FVM_Value args[2], error;
    FVM_Result result = fvm_value_string_bytes(args, message.begin(), message.size());
    if (result == FVM_OK)
    {
        fvm_value_number(args + 1, DefinitionMissing);
        result = construct_error(context, NativeReferenceError, 2, args, error);
    }
    return result == FVM_OK ? fvm_exception_raise(context, &error) : result;
}


/* EN: Compare complete strings, preserving counted namespace and identifier boundaries.
 * RU: Сравнить полные строки, сохраняя границы пространства и имени. */
bool same(const FVM_Value &a, const FVM_Value &b)
{
    const size_t length = fvm_value_string_size(&a);
    return length == fvm_value_string_size(&b) && (!length || !std::memcmp(a.string, b.string, length));
}
}


/* EN/RU: See reflection.hpp. / См. reflection.hpp. */
FVM_Result object_class_name(Script &script, const FVM_Value &value, FVM_Value &out)
{
    const FVM_AVM2Movie *domain = instance_domain(script.context, value);
    if (domain)
    {
        const size_t index = instance(*domain, value).index;
        if (index != FVM_AVM2_NO_CLASS)
        {
            out = domain->classes[index].name;
            return FVM_OK;
        }
    }
    if (value.type == FVM_VALUE_NULL || value.type == FVM_VALUE_UNDEFINED)
    {
        return fvm_value_string(&out, value.type == FVM_VALUE_NULL ? "Null" : "Undefined");
    }
    if (class_index(script.movie, value) != FVM_AVM2_NO_CLASS || builtin_class_id(script.context, value) != NoNative)
    {
        return fvm_value_string(&out, "Class");
    }
    FVM_Value full;
    const FVM_Result result = native_name(native_type(script.context, value), false, full);
    if (result != FVM_OK || full.type != FVM_VALUE_STRING)
    {
        return result == FVM_OK ? fvm_value_string(&out, "Object") : result;
    }
    FVM_Value package;
    split(full, package, out);
    return FVM_OK;
}


/* EN/RU: See reflection.hpp. / См. reflection.hpp. */
FVM_Result builtin_class_local_name(GlobalNative id, FVM_Value &out)
{
    FVM_Value full;
    const FVM_Result result = native_name(id, false, full);
    if (result != FVM_OK || full.type != FVM_VALUE_STRING)
    {
        return result == FVM_OK ? FVM_NOT_FOUND : result;
    }
    FVM_Value package;
    split(full, package, out);
    return FVM_OK;
}


/* EN/RU: See reflection.hpp. / См. reflection.hpp. */
GlobalNative reflection_utility(const FVM_Value &name)
{
    for (size_t i = 0; i < sizeof(Utilities) / sizeof(*Utilities); ++i)
    {
        if (load_name(name, Utilities[i]))
        {
            return static_cast<GlobalNative>(NativeGetDefinitionByName + i);
        }
    }
    return NoNative;
}


/* EN/RU: See reflection.hpp. / См. reflection.hpp. */
bool is_reflection_utility(GlobalNative id)
{
    return id >= NativeGetDefinitionByName && id <= NativeGetQualifiedSuperclassName;
}


/* [GC:] EN/RU: See reflection.hpp. / См. reflection.hpp. */
FVM_Result bind_reflection(Script &script, GlobalNative id, FVM_Value &out)
{
    FVM_Value key;
    fvm_value_string(&key, Utilities[id - NativeGetDefinitionByName]);
    return bind_core_method(script, script.global(), key, 1, out);
}


/* [GC:] EN/RU: See reflection.hpp. / См. reflection.hpp. */
FVM_Result ReflectionOperation::call(GlobalNative id, size_t count, const FVM_Value *args, FVM_Value &out)
{
    Script &script = frame_.script_;
    FVM_Context *context = script.context;
    if (count != 1)
    {
        return raise_error(context, NativeArgumentError, "Reflection expects one argument", FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    if (id != NativeGetDefinitionByName)
    {
        const bool super = id == NativeGetQualifiedSuperclassName;
        size_t index = class_index(script.movie, args[0]);
        if (index == FVM_AVM2_NO_CLASS)
        {
            index = instance(script.movie, args[0]).index;
        }
        if (index != FVM_AVM2_NO_CLASS)
        {
            const Class &klass = script.movie.classes[index];
            if (!super)
            {
                return authored_name(context, klass, out);
            }
            return klass.base_class == FVM_AVM2_NO_CLASS ? native_name(klass.base, false, out) :
                authored_name(context, script.movie.classes[klass.base_class], out);
        }
        if (!super && (args[0].type == FVM_VALUE_NULL || args[0].type == FVM_VALUE_UNDEFINED))
        {
            return fvm_value_string(&out, args[0].type == FVM_VALUE_NULL ? "null" : "void");
        }
        return native_name(native_type(context, args[0]), super, out);
    }
    fvm_detail::vector<FVM_Value> values(2);
    FVM_ValueVectorRootScope roots(context, values);
    values[0] = args[0];
    FVM_Result result = frame_.coerce_operand(values[0], StringType, FVM_AVM2_NO_CLASS, true);
    if (result != FVM_OK)
    {
        return result;
    }
    result = application_domain(*script.movie.resource, values[1]);
    if (result == FVM_OK)
    {
        result = lookup_application_definition(script, *values[1].object, values[0], false, frame_.available_, frame_.depth_ + 1, out);
    }
    return result == FVM_NOT_FOUND ? missing_definition(context, values[0]) : result;
}


#include "reflection_definitions.inc"

}
