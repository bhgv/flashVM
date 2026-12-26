/* Copyright (c) 2026 bhgv
 * [GC:] EN: ShaderFilter managed properties and shared extent geometry.
 * RU: Управляемые поля ShaderFilter и общая геометрия расширений.
 */
#include "shader_filter.hpp"
#include "shader_filter_bitmap.hpp"
#include "shader_snapshot.hpp"
#include "activation.hpp"
#include "abc_ids.h"
#include "core_members.hpp"
#include "host_bindings.hpp"
#include "library_values.hpp"
#include "loader_state.hpp"
#include "../core/object_root_scope.hpp"
#include "../core/value_vector_root_scope.hpp"
#include "../standard/bitmap_state.hpp"
#include "../standard/clip_filters.hpp"
#include "flashvm/standard.h"

namespace fvm_avm2
{
namespace
{
using namespace fvm_movieclip_storage;


/* EN: Translate a declared property into a managed slot offset.
 * RU: Преобразовать объявленное свойство в смещение управляемой ячейки. */
size_t filter_slot(const FVM_Value &name)
{
    const char *const fields[] = {"shader", "leftExtension", "topExtension",
        "rightExtension", "bottomExtension"};
    size_t i = 0;
    for (; i < sizeof(fields) / sizeof(fields[0]); ++i)
    {
        if (core_name(name, fields[i]))
        {
            break;
        }
    }
    return i;
}


/* [GC:] EN: Coerce a rooted assignment before publishing it.
 * RU: Привести удержанное присваивание до публикации. */
FVM_Result convert(FVM_Context *context, size_t slot, FVM_Value &value)
{
    const FVM_Result status = coerce(context, value, slot ? IntType : ShaderType);
    if (status == FVM_ERROR)
    {
        return raise_error(context, NativeTypeError, "Invalid ShaderFilter property",
            FVM_AVM2_COERCION_ERROR);
    }
    return status == FVM_OK ? fvm_native_result(context, FVM_OK, &value) : status;
}


/* [GC:] EN: Prepare the private execution copy before publishing a Shader assignment.
 * RU: Подготовить частную копию исполнения до публикации Shader. */
FVM_Result capture(FVM_Context *context, const FVM_Value &source, FVM_Value &out)
{
    const FVM_Result status = snapshot_shader(context, source, out);
    return status == FVM_INVALID_ARGUMENT ?
        raise_error(context, NativeArgumentError, "Invalid ShaderFilter shader state", 2004) : status;
}
}


/* EN/RU: See shader_filter.hpp. / См. shader_filter.hpp. */
bool shader_filter_property(const FVM_Value &name)
{
    return filter_slot(name) < 5U;
}


/* EN/RU: See shader_filter.hpp. / См. shader_filter.hpp. */
size_t shader_filter_arity(const FVM_Value &name)
{
    return core_name(name, "clone") ? 0U : FVM_AVM2_NO_METHOD;
}


/* EN/RU: See shader_filter.hpp. / См. shader_filter.hpp. */
FVM_Result construct_shader_filter(FVM_Context *context, size_t count,
    const FVM_Value *args, FVM_Value &out)
{
    if (count > 1)
    {
        return raise_error(context, NativeArgumentError, "Wrong ShaderFilter constructor arity",
            FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    fvm_detail::vector<FVM_Value> values(2);
    FVM_ValueVectorRootScope roots(context, values);
    values[0] = count ? args[0] : object(0);
    FVM_Result status = convert(context, 0, values[0]);
    if (status != FVM_OK)
    {
        return status;
    }
    status = capture(context, values[0], values[1]);
    if (status != FVM_OK)
    {
        return status;
    }
    FVM_Value created;
    status = new_library_value(context, NativeShaderFilter, created);
    if (status != FVM_OK)
    {
        return status;
    }
    FVM_ObjectRootScope root(context, created.object);
    created.object->indexed[LibraryFirst] = values[0];
    created.object->indexed[LibrarySixth] = values[1];
    for (size_t i = 1; i < 5; ++i)
    {
        created.object->indexed[LibraryFirst + i] = number(0);
    }
    out = created;
    return FVM_OK;
}


/* EN/RU: See shader_filter.hpp. / См. shader_filter.hpp. */
FVM_Result read_shader_filter(FVM_Object &filter, const FVM_Value &name, FVM_Value &out)
{
    const size_t slot = filter_slot(name);
    if (slot >= 5)
    {
        return FVM_NOT_FOUND;
    }
    out = load_slot(&filter, LibraryFirst + slot);
    return FVM_OK;
}


/* EN/RU: See shader_filter.hpp. / См. shader_filter.hpp. */
FVM_Result write_shader_filter(FVM_Object &filter, const FVM_Value &name, const FVM_Value &value)
{
    const size_t slot = filter_slot(name);
    if (slot >= 5)
    {
        return raise_error(filter.owner, NativeReferenceError, "Unknown ShaderFilter property",
            FVM_AVM2_SEALED_WRITE_ERROR);
    }
    fvm_detail::vector<FVM_Value> values(2);
    FVM_ValueVectorRootScope roots(filter.owner, values);
    values[0] = value;
    FVM_Result status = convert(filter.owner, slot, values[0]);
    if (status == FVM_OK && slot == 0)
    {
        status = capture(filter.owner, values[0], values[1]);
    }
    if (status == FVM_OK)
    {
        if (slot == 0)
        {
            filter.indexed[LibrarySixth] = values[1];
        }
        filter.indexed[LibraryFirst + slot] = values[0];
    }
    return status;
}


/* EN/RU: See shader_filter.hpp. / См. shader_filter.hpp. */
FVM_Result call_shader_filter(FVM_Object &filter, const FVM_Value &name, size_t count, FVM_Value &out)
{
    if (!core_name(name, "clone"))
    {
        return FVM_NOT_FOUND;
    }
    if (count)
    {
        return raise_error(filter.owner, NativeArgumentError, "ShaderFilter clone takes no arguments",
            FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    /* EN: Historical ShaderFilter inherits the null-returning AS3 clone.
     * RU: Исторический ShaderFilter наследует возвращающий null clone AS3. */
    out = object(0);
    return FVM_OK;
}


/* EN/RU: See shader_filter.hpp. / См. shader_filter.hpp. */
void shader_filter_extensions(const FVM_Object &filter, FVM_PbjFilterExtensions &out)
{
    out.left = static_cast<int32_t>(load_slot(&filter, LibrarySecond).number);
    out.top = static_cast<int32_t>(load_slot(&filter, LibraryThird).number);
    out.right = static_cast<int32_t>(load_slot(&filter, LibraryFourth).number);
    out.bottom = static_cast<int32_t>(load_slot(&filter, LibraryFifth).number);
}


/* EN/RU: See shader_filter.hpp. / См. shader_filter.hpp. */
FVM_Result shader_filter_bitmap_method(FVM_Object &bitmap, const FVM_Value &name,
    size_t count, const FVM_Value *args, FVM_Value &out)
{
    FVM_Context *context = bitmap.owner;
    const bool bounds = core_name(name, "generateFilterRect") && count == 2;
    const bool apply = core_name(name, "applyFilter") && count == 4;
    if ((!bounds && !apply) ||
        library_value_id(context, args[bounds ? 1 : 3]) != NativeShaderFilter)
    {
        return FVM_NOT_FOUND;
    }
    if (apply)
    {
        return apply_shader_filter(bitmap, args, out);
    }
    const FVM_BitmapState *pixels = fvm_bitmap_pixels(&bitmap);
    FVM_PbjFilterExtensions extensions;
    shader_filter_extensions(*args[1].object, extensions);
    FVM_PbjFilterBounds rect;
    const FVM_Result status = fvm_pbj_filter_bounds(pixels->width, pixels->height, &extensions, &rect);
    if (status != FVM_OK)
    {
        return status;
    }
    const FVM_Value fields[] = {number(rect.x), number(rect.y), number(rect.width), number(rect.height)};
    FVM_Object *created = 0;
    const FVM_Result result = fvm_construct(context, "flash.geom.Rectangle", 4, fields, &created);
    if (result == FVM_OK)
    {
        out = object(created);
    }
    return result;
}


/* EN/RU: See shader_filter.hpp. / См. shader_filter.hpp. */
FVM_Result shader_filter_display_write(FVM_Context *context, FVM_Object *clip,
    const FVM_Value &value)
{
    if (value.type == FVM_VALUE_OBJECT && value.object)
    {
        const Slots &entries = value.object->indexed;
        for (Slots::const_iterator i = entries.begin(); i != entries.end(); ++i)
        {
            if (library_value_id(context, i->second) == NativeShaderFilter)
            {
                return raise_error(context, NativeIllegalOperationError, "ShaderFilter display adapter not implemented",
                    FVM_AVM2_UNIMPLEMENTED_METHOD_ERROR);
            }
        }
    }
    return fvm_clip_effect_write(context, clip, true, value);
}
}
