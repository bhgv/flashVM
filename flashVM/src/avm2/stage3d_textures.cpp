/* Copyright (c) 2026 bhgv
 * [GC:] EN: Managed Texture and CubeTexture staging over the shared GraphicsDevice.
 * All storage uses its owner lease; no GPU sampling or managed pointers in the provider.
 * RU: Управляемые Texture и CubeTexture поверх общего GraphicsDevice.
 * Хранилище принадлежит устройству; без GPU-сэмплинга и управляемых указателей в провайдере.
 */
#include "stage3d_private.hpp"
#include "../capi/graphics_streaming.h"
#include "abc_ids.h"
#include "byte_array.hpp"
#include "byte_array_shared.hpp"
#include "core_members.hpp"
#include "caller_api_level.hpp"
#include "host_bindings.hpp"
#include "loader_state.hpp"
#include "../core/object_root_scope.hpp"
#include "../gc/common/weak_object.hpp"
#include "../standard/movieclip_storage.hpp"
#include "../standard/bitmap_state.hpp"
#include "flashvm/graphics_texture.h"
#include <new>

namespace fvm_avm2
{
namespace
{


/* EN: Native ownership only; survives collection in either context/texture order.
 * RU: Только нативное владение; порядок сборки контекста и текстуры произволен. */
struct TextureResource
{
    Stage3DDeviceLease *lease; /* Retained lease / Удерживаемая запись. */
    FVM_GraphicsHandle handle; /* Same-device token / Токен устройства. */
    bool large; /* Extended API admission / Допуск расширенного API. */
    FVM_WeakObjectRef context; /* [GC:] Explicit-dispose observer / Наблюдатель dispose. */


    /* [GC:] EN: Observe a rooted creator; token installed after allocation.
     * RU: Наблюдать удерживаемого создателя; токен устанавливается после выделения. */
    explicit TextureResource(FVM_Object &owner) : lease(0), handle(), large(false), context(owner)
    {
    }
};


/* EN: Retire opaque texture storage and release its lease, if still live.
 * Called from explicit disposal or GC, never accesses a managed object.
 * RU: Освободить непрозрачную текстуру и ссылку на запись, если устройство живо.
 * Вызывается при dispose или GC; не обращается к управляемым объектам. */
void release_texture(void *opaque)
{
    TextureResource *texture = static_cast<TextureResource *>(opaque);
    if (texture->lease->device)
    {
        fvm_graphics_texture_dispose(texture->lease->device, texture->handle);
    }
    release_stage3d_lease(texture->lease);
    delete texture;
}


/* [GC:] EN: Reject a range before allocating or modifying the device.
 * RU: Отклонить диапазон до выделения и изменения устройства. */
FVM_Result range_error(FVM_Context *context)
{
    return raise_error(context, NativeRangeError, "Texture range is invalid", 0);
}


/* [GC:] EN: Create one zero-filled Texture/CubeTexture through the owner lease.
 * Rooted values have the factory signature. Validate and charge exact native
 * layout before allocation. The optimization hint has no CPU storage effect.
 * RU: Создать обнулённую Texture/CubeTexture через запись владельца.
 * Удерживаемые values соответствуют фабрике. Проверить и учесть точную
 * разметку до выделения. Подсказка оптимизации не влияет на хранилище CPU. */
FVM_Result create(FVM_Object &context_handle, GlobalNative texture_id, fvm_detail::vector<FVM_Value> &values,
                  FVM_Value &out, FVM_ExecutionWorkScope &work)
{
    FVM_Context *context = context_handle.owner;
    const bool cube = texture_id == NativeCubeTexture;
    const bool rectangle = texture_id == NativeRectangleTexture;
    const size_t format_index = cube ? 1U : 2U;
    for (size_t i = 0; i < values.size(); ++i)
    {
        const Type type = i < format_index ? IntType :
            i == format_index ? StringType : i == format_index + 1U ? BooleanType : IntType;
        const FVM_Result result = coerce(context, values[i], type);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    FVM_GraphicsTextureEncoding encoding = FVM_GRAPHICS_TEXTURE_RGBA;
    const bool alpha = core_name(values[format_index], "compressedAlpha");
    if (alpha || core_name(values[format_index], "compressed"))
    {
        if (rectangle || values[format_index + 1U].boolean ||
            (alpha && !caller_api_at_least(context, FVM_AVM2_API_FP11_4)))
        {
            return context3d_result(context, FVM_UNSUPPORTED);
        }
        encoding = alpha ? FVM_GRAPHICS_TEXTURE_DXT5 : FVM_GRAPHICS_TEXTURE_DXT1;
    }
    else if (!core_name(values[format_index], "bgra"))
    {
        return context3d_result(context, FVM_UNSUPPORTED);
    }
    Stage3DDeviceLease *lease = context3d_live_lease(context_handle);
    if (!lease || !lease->device)
    {
        return context3d_result(context, FVM_NOT_FOUND);
    }
    if (rectangle && lease->constrained)
    {
        return context3d_result(context, FVM_UNSUPPORTED);
    }
    const bool extended = lease->extended && !cube && encoding == FVM_GRAPHICS_TEXTURE_RGBA &&
        caller_api_at_least(context, FVM_AVM2_API_FP11_8);
    const unsigned int maximum = extended ? FVM_GRAPHICS_TEXTURE_EXTENDED_MAX_DIM : FVM_GRAPHICS_TEXTURE_MAX_DIM;
    const double height = cube ? values[0].number : values[1].number;
    if (values[0].number <= 0 || values[0].number > maximum ||
        height <= 0 || height > maximum)
    {
        return range_error(context);
    }
    const unsigned int w = static_cast<unsigned int>(values[0].number);
    const unsigned int h = static_cast<unsigned int>(height);
    const unsigned int faces = cube ? FVM_GRAPHICS_TEXTURE_CUBE : FVM_GRAPHICS_TEXTURE_2D;
    const size_t stream_index = format_index + 2U;
    const double stream = values.size() > stream_index ? values[stream_index].number : 0;
    unsigned int max_stream = 0;
    for (unsigned int side = w < h ? w : h; side > 1U; side /= 2U)
    {
        ++max_stream;
    }
    if (stream < 0 || stream > max_stream || (stream > 0 && values[format_index + 1U].boolean))
    {
        return context3d_result(context, FVM_INVALID_ARGUMENT);
    }
    FVM_GraphicsTextureInfo layout;
    layout.struct_size = sizeof(layout);
    const bool large = w > FVM_GRAPHICS_TEXTURE_MAX_DIM || h > FVM_GRAPHICS_TEXTURE_MAX_DIM;
    FVM_Result result = large ? fvm_graphics_texture_layout_extended(w, h, rectangle ? 1U : 0U, rectangle, &layout) :
        (rectangle ? fvm_graphics_texture_layout_rectangle(w, h, &layout) :
         fvm_graphics_texture_layout(w, h, faces, 0, &layout));
    if (result != FVM_OK || layout.bytes > byte_array_limit(context))
    {
        return range_error(context);
    }
    result = charge_byte_array(work, layout.bytes);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_Value value;
    result = new_library_value(context, texture_id, value);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope root(context, value.object);
    TextureResource *texture = new (std::nothrow) TextureResource(context_handle);
    if (!texture)
    {
        return FVM_OUT_OF_MEMORY;
    }
    result = large ? fvm_graphics_texture_create_extended(lease->device, w, h, rectangle ? 1U : 0U,
        rectangle, &texture->handle) : (rectangle ? fvm_graphics_texture_create_rectangle(lease->device, w, h,
            &texture->handle) : fvm_graphics_texture_create_encoded(lease->device, w, h, faces, 0, encoding, &texture->handle));
    if (result != FVM_OK)
    {
        delete texture;
        return context3d_result(context, result);
    }
    if (stream > 0)
    {
        result = fvm_graphics_texture_enable_streaming(lease->device, texture->handle,
            static_cast<unsigned int>(stream));
        if (result != FVM_OK)
        {
            fvm_graphics_texture_dispose(lease->device, texture->handle);
            delete texture;
            return context3d_result(context, result);
        }
    }
    texture->large = large;
    texture->lease = lease;
    ++lease->owners;
    value.object->resource = texture;
    value.object->release_resource = release_texture;
    out = value;
    return FVM_OK;
}


/* [GC:] EN: Upload one matching mip rectangle from a rooted live BitmapData.
 * FlashVM's writable BitmapData storage already uses straight RGBA8. Copy
 * that exact representation through the C API; the provider never retains it.
 * RU: Загрузить совпадающий уровень из удерживаемого живого BitmapData.
 * Изменяемое BitmapData FlashVM уже содержит straight RGBA8. Копировать
 * именно эти байты через C API; провайдер не удерживает указатель. */
FVM_Result upload_bitmap(FVM_Context *context, TextureResource &texture,
    const FVM_Value &source, unsigned int face, unsigned int mip,
    const FVM_GraphicsTextureLevel &level, FVM_ExecutionWorkScope &work)
{
    const FVM_BitmapState *bitmap = source.type == FVM_VALUE_OBJECT && source.object &&
        source.object->owner == context ? fvm_bitmap_pixels(source.object) : 0;
    if (!bitmap)
    {
        return raise_error(context, NativeTypeError, "Texture upload requires BitmapData", 1034);
    }
    if (bitmap->disposed || bitmap->deferred)
    {
        return context3d_result(context, FVM_INVALID_ARGUMENT);
    }
    if (bitmap->width != level.width || bitmap->height != level.height ||
        bitmap->pixels.size() != level.bytes)
    {
        return range_error(context);
    }
    const FVM_Result result = charge_byte_array(work, level.bytes);
    if (result != FVM_OK)
    {
        return result;
    }
    return context3d_result(context, fvm_graphics_texture_upload(texture.lease->device,
        texture.handle, face, mip, &bitmap->pixels[0], level.bytes));
}


/* [GC:] EN: Snapshot complete packed BGRA bytes at an absolute source offset,
 * convert to native RGBA8, and upload. No ByteArray position/endian changes.
 * RU: Скопировать все плотные BGRA-байты с абсолютного смещения,
 * преобразовать в нативный RGBA8 и загрузить. Не менять position/endian. */
FVM_Result upload_bytes(FVM_Context *context, TextureResource &texture,
    const FVM_Value &source, size_t offset, unsigned int face, unsigned int mip,
    const FVM_GraphicsTextureLevel &level, FVM_ExecutionWorkScope &work)
{
    const ByteArray *bytes = byte_array(context, source);
    if (!bytes)
    {
        return raise_error(context, NativeTypeError, "Texture upload requires ByteArray", 1034);
    }
    Bytes rgba;
    const FVM_Result result = snapshot_visible_byte_range(*bytes, work, offset, level.bytes,
        byte_array_limit(context), rgba);
    if (result == FVM_INVALID_ARGUMENT)
    {
        return range_error(context);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    for (size_t i = 0; i < rgba.size(); i += 4)
    {
        const unsigned char blue = rgba[i];
        rgba[i] = rgba[i + 2];
        rgba[i + 2] = blue;
    }
    return context3d_result(context, fvm_graphics_texture_upload(texture.lease->device,
        texture.handle, face, mip, &rgba[0], level.bytes));
}


/* [GC:] EN: Coerce all numeric args before borrowing the resource; reentrant
 * conversions may dispose the texture or device. Resolve exact mip bounds.
 * RU: Преобразовать все числа до заимствования ресурса: преобразование
 * может удалить текстуру или устройство. Разрешить точные границы уровня. */
FVM_Result upload(FVM_Object &handle, bool cube, bool bytes,
    fvm_detail::vector<FVM_Value> &values, FVM_ExecutionWorkScope &work)
{
    FVM_Context *context = handle.owner;
    for (size_t i = 1; i < values.size(); ++i)
    {
        const FVM_Result result = coerce(context, values[i], UIntType);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    TextureResource *texture = static_cast<TextureResource *>(handle.resource);
    if (!texture || !texture->lease->device)
    {
        return context3d_result(context, FVM_NOT_FOUND);
    }
    if (texture->large && !caller_api_at_least(context, FVM_AVM2_API_FP11_8))
    {
        return context3d_result(context, FVM_UNSUPPORTED);
    }
    const size_t side_index = bytes ? 2U : 1U;
    const size_t mip_index = side_index + (cube ? 1U : 0U);
    const unsigned int face = cube ? static_cast<unsigned int>(values[side_index].number) : 0U;
    const unsigned int mip = values.size() > mip_index ?
        static_cast<unsigned int>(values[mip_index].number) : 0U;
    FVM_GraphicsTextureLevel level;
    level.struct_size = sizeof(level);
    const FVM_Result result = fvm_graphics_texture_level(texture->lease->device,
        texture->handle, face, mip, &level);
    if (result != FVM_OK)
    {
        return result == FVM_INVALID_ARGUMENT ? range_error(context) : context3d_result(context, result);
    }
    return bytes ? upload_bytes(context, *texture, values[0],
        static_cast<size_t>(values[1].number), face, mip, level, work) :
        upload_bitmap(context, *texture, values[0], face, mip, level, work);
}


/* [GC:] EN: Coerce offset/async before resolving resource. Synchronous
 * and asynchronous legacy opaque compressed ATF share validation.
 * RU: Преобразовать offset/async до разрешения ресурса. Синхронный и
 * асинхронный старый непрозрачный ATF используют общую проверку. */
FVM_Result upload_compressed(FVM_Object &handle, fvm_detail::vector<FVM_Value> &values,
    FVM_ExecutionWorkScope &work)
{
    FVM_Context *context = handle.owner;
    FVM_Result result = coerce(context, values[1], UIntType);
    if (result == FVM_OK && values.size() == 3U)
    {
        result = coerce(context, values[2], BooleanType);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    const TextureResource *texture = static_cast<const TextureResource *>(handle.resource);
    if (!texture || !texture->lease->device)
    {
        return context3d_result(context, FVM_NOT_FOUND);
    }
    FVM_Object *owner = texture->context.get();
    FVM_ObjectRootScope root(context, owner);
    if (!owner || context3d_live_lease(*owner) != texture->lease)
    {
        return context3d_result(context, FVM_NOT_FOUND);
    }
    return stage3d_upload_atf(handle, *owner, *texture->lease, texture->handle,
        values[0], static_cast<size_t>(values[1].number), values.size() == 3U && values[2].boolean, work);
}


/* [GC:] EN: Coerce slot before resolving live owner and texture. Only a
 * successful native bind publishes a strong GC edge; null unbinds.
 * RU: Привести слот до разрешения живого владельца и текстуры. Сильная
 * GC-связь публикуется только при успехе нативной привязки; null снимает. */
FVM_Result bind(FVM_Object &handle, fvm_detail::vector<FVM_Value> &values)
{
    FVM_Context *context = handle.owner;
    FVM_Result result = coerce(context, values[0], IntType);
    if (result != FVM_OK)
    {
        return result;
    }
    Stage3DDeviceLease *lease = context3d_live_lease(handle);
    if (!lease || !lease->device)
    {
        return context3d_result(context, FVM_NOT_FOUND);
    }
    const bool standard = stage3d_standard_caller(context, lease);
    const unsigned int slots = standard ? FVM_GRAPHICS_AGAL2_TEXTURE_SLOTS : FVM_GRAPHICS_TEXTURE_SLOTS;
    if (values[0].number < 0 || values[0].number >= slots)
    {
        return range_error(context);
    }
    const unsigned int slot = static_cast<unsigned int>(values[0].number);
    FVM_Value &value = values[1];
    if (value.type == FVM_VALUE_UNDEFINED)
    {
        value = fvm_movieclip_storage::object(0);
    }
    FVM_GraphicsHandle token = {0, 0};
    if (value.type != FVM_VALUE_NULL)
    {
        result = stage3d_texture_handle(context, lease, value, token);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    result = standard ? fvm_graphics_texture_bind2(lease->device, slot, token) :
        fvm_graphics_texture_bind(lease->device, slot, token);
    if (result == FVM_OK)
    {
        handle.indexed[ContextTextureFirst + slot] = value;
    }
    return context3d_result(context, result);
}


/* [GC:] EN: Clear only slots holding this wrapper. The weak owner is rooted
 * while detaching, but finalizer release never visits the managed heap.
 * RU: Очистить только слоты этой обёртки. Слабый владелец удерживается при
 * отсоединении; финализатор не обращается к управляемой куче. */
void dispose_texture(FVM_Object &handle)
{
    TextureResource *texture = static_cast<TextureResource *>(handle.resource);
    if (!texture)
    {
        return;
    }
    FVM_Object *owner = texture->context.get();
    if (owner)
    {
        FVM_ObjectRootScope root(handle.owner, owner);
        stage3d_atf_cancel(*owner, *texture->lease, texture->handle);
        if (load_object(owner, ContextRenderTarget) == &handle)
        {
            stage3d_drop_target(*owner);
        }
        for (unsigned int slot = 0; slot < FVM_GRAPHICS_AGAL2_TEXTURE_SLOTS; ++slot)
        {
            if (load_object(owner, ContextTextureFirst + slot) == &handle)
            {
                owner->indexed[ContextTextureFirst + slot] = fvm_movieclip_storage::object(0);
            }
        }
    }
    release_texture(texture);
    handle.resource = 0;
    handle.release_resource = 0;
}
}


/* [GC:] EN/RU: Contract/Договор — stage3d_private.hpp. */
FVM_Result stage3d_texture_handle(FVM_Context *context, Stage3DDeviceLease *lease,
    const FVM_Value &value, FVM_GraphicsHandle &out)
{
    const GlobalNative id = library_value_id(context, value);
    if (id != NativeTexture && id != NativeCubeTexture && id != NativeRectangleTexture)
    {
        return raise_error(context, NativeTypeError, "TextureBase required", 1034);
    }
    if (id == NativeRectangleTexture && !caller_api_at_least(context, FVM_AVM2_API_FP11_8))
    {
        return context3d_result(context, FVM_UNSUPPORTED);
    }
    const TextureResource *texture = static_cast<const TextureResource *>(value.object->resource);
    if (!texture || texture->lease != lease)
    {
        return context3d_result(context, FVM_INVALID_ARGUMENT);
    }
    if (texture->large && !caller_api_at_least(context, FVM_AVM2_API_FP11_8))
    {
        return context3d_result(context, FVM_UNSUPPORTED);
    }
    out = texture->handle;
    return FVM_OK;
}


/* [GC:] EN/RU: Contract/Договор — stage3d_private.hpp. */
FVM_Result call_stage3d_texture(FVM_Object &handle, GlobalNative id, const FVM_Value &name,
    fvm_detail::vector<FVM_Value> &values, FVM_Value &out, FVM_ExecutionWorkScope &work)
{
    if (id == NativeContext3D)
    {
        if (core_name(name, "setTextureAt"))
        {
            return bind(handle, values);
        }
        if (core_name(name, "setRenderToTexture") || core_name(name, "setRenderToBackBuffer"))
        {
            return call_stage3d_target(handle, name, values, work);
        }
        return create(handle, core_name(name, "createRectangleTexture") ? NativeRectangleTexture :
            core_name(name, "createCubeTexture") ? NativeCubeTexture : NativeTexture, values, out, work);
    }
    if (core_name(name, "dispose"))
    {
        dispose_texture(handle);
        return FVM_OK;
    }
    if (core_name(name, "uploadCompressedTextureFromByteArray"))
    {
        return upload_compressed(handle, values, work);
    }
    return upload(handle, id == NativeCubeTexture, core_name(name, "uploadFromByteArray"), values, work);
}
}
