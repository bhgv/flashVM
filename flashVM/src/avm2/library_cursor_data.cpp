/* Copyright (c) 2026 bhgv
 * [GC:] EN: Managed cursor descriptions become independent, copied host frames.
 * RU: Управляемые описания курсора преобразуются в независимые копии кадров хоста.
 */
#include "library_cursor_data.hpp"
#include "library_values.hpp"
#include "builtin_version.hpp"
#include "domain_resource.hpp"
#include "abc_ids.h"
#include "core_members.hpp"
#include "host_bindings.hpp"
#include "loader_state.hpp"
#include "../standard/movieclip_storage.hpp"
#include "bitmap.hpp"
#include "vector_value.hpp"
#include "../core/value_vector_root_scope.hpp"
#include "../standard/bitmap_state.hpp"
#include "flashvm/cursor_image.h"
#include <cfloat>
#include <cstring>

namespace fvm_avm2
{
namespace
{
using namespace fvm_movieclip_storage;


/* EN: Managed and type-checked slots; no raw VM references in native registry.
 * RU: Управляемые проверенные поля; в нативном реестре нет ссылок на объекты VM. */
const char *const Fields[] = {"data", "frameRate", "hotSpot"};
const Type Types[] = {VectorBitmapDataType, NumberType, PointType};

size_t field(const FVM_Value &name)
{
    for (size_t i = 0; i < sizeof(Fields) / sizeof(*Fields); ++i)
    {
        if (core_name(name, Fields[i]))
        {
            return i;
        }
    }
    return FVM_AVM2_NO_METHOD;
}


FVM_Result invalid(FVM_Context *context, const char *description)
{
    return raise_error(context, NativeArgumentError, description, 2008);
}


/* EN: Resolve the declaring plan, not the current root SWF version.
 * RU: Определить объявляющий план, не версию текущего корневого SWF. */
bool admitted(FVM_Context *context)
{
    const FVM_AVM2Movie *movie = fvm_avm2_domain_plan(context->avm2_calling_movie);
    return movie && native_api_level(movie->swf_version, movie->api_profile) >= FVM_AVM2_API_FP10_2;
}


/* [GC:] EN: Pin all source operands before any accessor may run.
 * Read the Point first, then obtain the exact frame vector and copy its
 * bytes without calling script or keeping a borrowed pixel pointer.
 * RU: Удержать исходные операнды до возможного выполнения accessor.
 * Сначала прочитать Point, затем точный вектор кадров и скопировать
 * байты без выполнения скрипта или сохранения указателя на пиксели. */
FVM_Result snapshot(FVM_Context *context, const FVM_Value &name, const FVM_Value &data)
{
    fvm_detail::vector<FVM_Value> values(5);
    FVM_ValueVectorRootScope roots(context, values);
    values[0] = name;
    values[1] = load_slot(data.object, LibraryFirst);
    const FVM_Value rate = load_slot(data.object, LibrarySecond);
    values[2] = load_slot(data.object, LibraryThird);
    if (values[2].type != FVM_VALUE_OBJECT || !values[2].object ||
        rate.type != FVM_VALUE_NUMBER || !(rate.number >= 0.0 && rate.number <= DBL_MAX))
    {
        return invalid(context, "Invalid cursor hotspot or frame rate");
    }
    FVM_Result status = fvm_object_get(context, values[2].object, "x", &values[3]);
    if (status == FVM_OK)
    {
        status = fvm_object_get(context, values[2].object, "y", &values[4]);
    }
    if (status != FVM_OK)
    {
        return status;
    }
    if (values[3].type != FVM_VALUE_NUMBER || values[4].type != FVM_VALUE_NUMBER)
    {
        return invalid(context, "Invalid cursor hotspot");
    }
    const double x = values[3].number, y = values[4].number;
    if (!(x >= 0 && x < FVM_CURSOR_IMAGE_MAX_EXTENT &&
          y >= 0 && y < FVM_CURSOR_IMAGE_MAX_EXTENT) ||
        x != static_cast<unsigned int>(x) || y != static_cast<unsigned int>(y))
    {
        return invalid(context, "Cursor hotspot outside pixel bounds");
    }
    const VectorValue *frames = vector_value(context, values[1]);
    if (!frames || frames->type != VectorBitmapDataType || frames->elements.empty() ||
        frames->elements.size() > FVM_CURSOR_IMAGE_MAX_FRAMES)
    {
        return invalid(context, "Invalid cursor frame vector");
    }
    FVM_CursorImage image;
    image.struct_size = sizeof(image);
    image.width = image.height = 0;
    image.frame_count = static_cast<unsigned int>(frames->elements.size());
    image.hotspot_x = static_cast<unsigned int>(x);
    image.hotspot_y = static_cast<unsigned int>(y);
    image.frame_rate = rate.number;
    image.rgba = 0;
    image.rgba_size = 0;

    /* EN: Bound the temporary allocation by the registry's per-image limit.
     * RU: Ограничить временное выделение пределом изображения реестра. */
    fvm_detail::vector<unsigned char> packed;
    size_t frame_bytes = 0;
    for (size_t i = 0; i < frames->elements.size(); ++i)
    {
        const FVM_Value &value = frames->elements[i];
        const FVM_BitmapState *bitmap = value.type == FVM_VALUE_OBJECT && value.object ?
            fvm_bitmap_pixels(value.object) : 0;
        if (!bitmap || bitmap->disposed || !bitmap->width || !bitmap->height ||
            bitmap->width > FVM_CURSOR_IMAGE_MAX_EXTENT || bitmap->height > FVM_CURSOR_IMAGE_MAX_EXTENT)
        {
            return invalid(context, "Invalid cursor BitmapData");
        }
        if (!i)
        {
            image.width = bitmap->width;
            image.height = bitmap->height;
            frame_bytes = static_cast<size_t>(image.width) * image.height * 4U;
            if (image.hotspot_x >= image.width || image.hotspot_y >= image.height)
            {
                return invalid(context, "Cursor hotspot outside image");
            }
            packed.resize(frame_bytes * image.frame_count);
        }
        if (bitmap->width != image.width || bitmap->height != image.height ||
            bitmap->pixels.size() != frame_bytes)
        {
            return invalid(context, "Cursor frames require equally sized materialized pixels");
        }
        std::memcpy(packed.begin() + frame_bytes * i, bitmap->pixels.begin(), frame_bytes);
    }
    image.rgba = packed.begin();
    image.rgba_size = packed.size();
    status = fvm_input_register_cursor(context, values[0].string, fvm_value_string_size(&values[0]), &image);
    return status == FVM_INVALID_ARGUMENT ? invalid(context, "Invalid cursor name or image") : status;
}
}


/* [GC:] EN/RU: See library_cursor_data.hpp. / См. library_cursor_data.hpp. */
FVM_Result construct_cursor_data(FVM_Context *context, size_t count, FVM_Value &out)
{
    if (count)
    {
        return raise_error(context, NativeArgumentError, "MouseCursorData takes no arguments",
            FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    fvm_detail::vector<FVM_Value> values(1);
    FVM_ValueVectorRootScope roots(context, values);
    FVM_Object *point = 0;
    FVM_Value zero[2] = {number(0), number(0)};
    FVM_Result status = fvm_construct(context, "flash.geom.Point", 2, zero, &point);
    if (status == FVM_OK)
    {
        values[0] = object(point);
        status = new_library_value(context, NativeMouseCursorData, out);
    }
    if (status == FVM_OK)
    {
        out.object->indexed[LibraryFirst] = object(0);
        out.object->indexed[LibrarySecond] = number(0);
        out.object->indexed[LibraryThird] = values[0];
    }
    return status;
}


/* EN/RU: See library_cursor_data.hpp. / См. library_cursor_data.hpp. */
FVM_Result read_cursor_data(FVM_Object &receiver, const FVM_Value &name, FVM_Value &out)
{
    const size_t index = field(name);
    if (index == FVM_AVM2_NO_METHOD)
    {
        return FVM_NOT_FOUND;
    }
    out = load_slot(&receiver, LibraryFirst + index);
    return FVM_OK;
}


/* [GC:] EN/RU: See library_cursor_data.hpp. / См. library_cursor_data.hpp. */
FVM_Result write_cursor_data(FVM_Object &receiver, const FVM_Value &name, const FVM_Value &value)
{
    const size_t index = field(name);
    if (index == FVM_AVM2_NO_METHOD)
    {
        return FVM_NOT_FOUND;
    }
    fvm_detail::vector<FVM_Value> converted(1);
    FVM_ValueVectorRootScope roots(receiver.owner, converted);
    converted[0] = value;
    const FVM_Result status = coerce(receiver.owner, converted[0], Types[index]);
    if (status == FVM_ERROR)
    {
        return raise_error(receiver.owner, NativeTypeError, "Incompatible MouseCursorData property",
            FVM_AVM2_COERCION_ERROR);
    }
    if (status == FVM_OK)
    {
        receiver.indexed[LibraryFirst + index] = converted[0];
    }
    return status;
}


size_t cursor_registration_arity(const FVM_Value &name)
{
    return core_name(name, "registerCursor") ? 2 :
        core_name(name, "unregisterCursor") ? 1 : FVM_AVM2_NO_METHOD;
}


/* [GC:] EN: Both interpreter and JIT reach this operation through the same
 * library dispatch; the actual registration uses the public host C API.
 * RU: Оба движка приходят через общий диспетчер библиотеки;
 * собственно регистрация использует публичный C API хоста. */
FVM_Result call_cursor_registration(FVM_Context *context, const FVM_Value &name, size_t count,
                                    const FVM_Value *args, FVM_Value &out)
{
    if (!admitted(context))
    {
        return raise_error(context, NativeReferenceError, "Unavailable Mouse method",
            FVM_AVM2_SEALED_READ_ERROR);
    }
    if (count != cursor_registration_arity(name))
    {
        return raise_error(context, NativeArgumentError, "Wrong number of cursor arguments",
            FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    fvm_detail::vector<FVM_Value> values(count);
    FVM_ValueVectorRootScope roots(context, values);
    for (size_t i = 0; i < count; ++i)
    {
        values[i] = args[i];
    }
    const FVM_Result status = coerce(context, values[0], StringType);
    if (status != FVM_OK)
    {
        return status;
    }
    if (values[0].type != FVM_VALUE_STRING || !fvm_value_string_size(&values[0]))
    {
        return invalid(context, "Invalid cursor name");
    }
    fvm_value_undefined(&out);
    if (count == 2)
    {
        if (library_value_id(context, values[1]) != NativeMouseCursorData)
        {
            return raise_error(context, NativeTypeError, "MouseCursorData required",
                FVM_AVM2_COERCION_ERROR);
        }
        return snapshot(context, values[0], values[1]);
    }
    const FVM_Result removed = fvm_input_unregister_cursor(context, values[0].string,
        fvm_value_string_size(&values[0]));
    return removed == FVM_INVALID_ARGUMENT || removed == FVM_NOT_FOUND ?
        invalid(context, "Invalid cursor name") : removed;
}
}
