/* Copyright (c) 2026 bhgv
 * [GC:] EN: Snapshot rooted ShaderInput images as finite float texture views.
 * RU: Снять удержанные изображения ShaderInput как конечные float-текстуры.
 */
#include "shader_job_texture.hpp"
#include "flashvm/pbj_rgba.h"
#include "activation.hpp"
#include "byte_array_shared.hpp"
#include "bitmap.hpp"
#include "core_members.hpp"
#include "instance.hpp"
#include "host_bindings.hpp"
#include "library_values.hpp"
#include "loader_state.hpp"
#include "vector_value.hpp"
#include "../standard/bitmap_state.hpp"
#include <cfloat>
#include <cstring>

namespace fvm_avm2
{
namespace
{
using namespace fvm_movieclip_storage;


/* EN: Read a positive dimension within the stable pixel-center profile.
 * RU: Прочитать положительный размер в профиле точных центров пикселей. */
bool extent(const FVM_Value &value, size_t &out)
{
    if (value.type != FVM_VALUE_NUMBER || !(value.number >= 1 &&
        value.number <= FVM_PBJ_TEXTURE_MAX_EXTENT))
    {
        return false;
    }
    out = static_cast<size_t>(value.number);
    return static_cast<double>(out) == value.number;
}


/* EN: Convert a finite double without coercion or user callbacks.
 * RU: Преобразовать конечный double без приведения или вызова пользователя. */
bool cell(double value, float &out)
{
    if (!(value >= -FLT_MAX && value <= FLT_MAX))
    {
        return false;
    }
    out = static_cast<float>(value);
    return true;
}


/* EN: Snapshot one raw LE binary32 word; source cursor is irrelevant.
 * RU: Снять одно сырое LE-слово binary32, позиция источника не важна. */
bool byte_cell(const Bytes &bytes, size_t index, float &out)
{
    const unsigned long word = static_cast<unsigned long>(
        read_byte_word(bytes.begin() + index * 4U, 4U, true));
    double value = 0;
    return fvm_pbj_binary32_number(word, &value) == FVM_OK && cell(value, out);
}


/* EN: Map an insufficient raw source to the historical texture size error.
 * RU: Преобразовать недостаточный сырой источник в историческую ошибку размера. */
FVM_Result short_source(FVM_Context *context)
{
    return raise_error(context, NativeArgumentError, "ShaderInput dimensions or source length invalid", 2165);
}
}


/* EN: Initialize an empty detached view.
 * RU: Инициализировать пустое отдельное представление. */
ShaderTextures::Binding::Binding()
{
    view.cells = 0;
    view.cell_count = view.width = view.height = 0;
    view.channels = 0;
}


/* EN: Empty mapping for the complete wire index space.
 * RU: Пустая карта всего пространства индексов формата. */
ShaderTextures::ShaderTextures() : border_(FVM_PBJ_TEXTURE_CLAMP)
{
    std::memset(indices_, 0, sizeof(indices_));
}


/* EN/RU: See shader_job_texture.hpp. / См. shader_job_texture.hpp. */
FVM_Result capture_shader_texture(FVM_Object &data, const FVM_PbjParameterInfo &param,
    FVM_ExecutionWorkScope &work, size_t &remaining, fvm_detail::vector<float> &cells,
    FVM_PbjTextureView &view, const FVM_BitmapState *override_bitmap)
{
    FVM_Context *context = data.owner;
    FVM_Value key;
    FVM_Result status = fvm_value_string_bytes(&key,
        reinterpret_cast<const char *>(param.name), param.name_size);
    FVM_Value descriptor;
    if (status == FVM_OK)
    {
        status = read_dynamic(&data, key, descriptor);
    }
    if (status != FVM_OK || library_value_id(context, descriptor) != NativeShaderInput)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const FVM_Value channels = load_slot(descriptor.object, LibrarySecond);
    const FVM_Value source = load_slot(descriptor.object, LibraryFifth);
    if (channels.type != FVM_VALUE_NUMBER || channels.number != param.texture_channels)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const ByteArray *bytes = override_bitmap ? 0 : byte_array(context, source);
    VectorValue *vector = override_bitmap ? 0 : vector_value(context, source);
    const FVM_BitmapState *bitmap = override_bitmap ? override_bitmap :
        bitmap_value_type(context, source) == BitmapDataType ? fvm_bitmap_pixels(source.object) : 0;
    if (bitmap && (bitmap->disposed || bitmap->deferred))
    {
        return raise_error(context, NativeArgumentError, "Invalid ShaderInput BitmapData", 2015);
    }
    if ((!bytes || bytes->read_end != static_cast<size_t>(-1) || !bytes->little) &&
        (!vector || vector->type != VectorNumberType) && !bitmap)
    {
        return FVM_INVALID_ARGUMENT;
    }
    size_t width = 0;
    size_t height = 0;
    if (bitmap)
    {
        width = bitmap->width;
        height = bitmap->height;
    }
    else if (!extent(load_slot(descriptor.object, LibraryThird), width) ||
        !extent(load_slot(descriptor.object, LibraryFourth), height))
    {
        return short_source(context);
    }
    if (!width || !height || width > FVM_PBJ_TEXTURE_MAX_EXTENT ||
        height > FVM_PBJ_TEXTURE_MAX_EXTENT || width > static_cast<size_t>(-1) / height)
    {
        return short_source(context);
    }
    const size_t pixels = width * height;
    if (param.texture_channels < 1 || param.texture_channels > 4 ||
        pixels > remaining / (sizeof(float) * param.texture_channels))
    {
        return FVM_OUT_OF_MEMORY;
    }
    const size_t count = pixels * param.texture_channels;
    if ((vector && vector->elements.size() < count) ||
        (bitmap && (pixels > static_cast<size_t>(-1) / 4U || bitmap->pixels.size() != pixels * 4U)))
    {
        return short_source(context);
    }
    bool short_bytes = false;
    if (bytes)
    {
        ByteArrayReadAccess access(*bytes);
        short_bytes = access.data().size() / 4U < count;
    }
    if (short_bytes)
    {
        return short_source(context);
    }
    status = charge_byte_array(work, count * sizeof(float));
    if (status != FVM_OK)
    {
        return status;
    }
    cells.resize(count);
    if (bitmap)
    {
        /* EN: Consume the original work budget one cell at a time; convert
         * each admitted row through the common C, straight-RGBA8 adapter.
         * RU: Учесть исходный бюджет по ячейкам; преобразовать допущенную
         * строку общим C-адаптером прямого RGBA8. */
        const size_t row_cells = width * param.texture_channels;
        const size_t row_bytes = width * 4U;
        for (size_t row = 0; row < height; ++row)
        {
            for (size_t i = 0; i < row_cells; ++i)
            {
                status = work.step();
                if (status != FVM_OK)
                {
                    return status;
                }
            }
            status = fvm_pbj_rgba8_texture(bitmap->pixels.begin() + row * row_bytes,
                row_bytes, width, 1, row_bytes, param.texture_channels,
                cells.begin() + row * row_cells, row_cells);
            if (status != FVM_OK)
            {
                return status;
            }
        }
    }
    else if (bytes)
    {
        {
            ByteArrayReadAccess access(*bytes);
            const Bytes &raw = access.data();
            short_bytes = raw.size() / 4U < count;
            if (!short_bytes)
            {
                for (size_t i = 0; i < count; ++i)
                {
                    status = work.step();
                    if (status != FVM_OK)
                    {
                        return status;
                    }
                    if (!byte_cell(raw, i, cells[i]))
                    {
                        return FVM_INVALID_ARGUMENT;
                    }
                }
            }
        }
        if (short_bytes)
        {
            return short_source(context);
        }
    }
    else
    {
        for (size_t i = 0; i < count; ++i)
        {
            status = work.step();
            if (status != FVM_OK)
            {
                return status;
            }
            if (vector->elements[i].type != FVM_VALUE_NUMBER || !cell(vector->elements[i].number, cells[i]))
            {
                return FVM_INVALID_ARGUMENT;
            }
        }
    }
    remaining -= count * sizeof(float);
    view.cells = cells.begin();
    view.cell_count = count;
    view.width = width;
    view.height = height;
    view.channels = param.texture_channels;
    return FVM_OK;
}


/* EN/RU: See shader_job_texture.hpp. / См. shader_job_texture.hpp. */
FVM_Result ShaderTextures::prepare(FVM_Object &data, const FVM_Pbj *program,
    const FVM_PbjFloatPlan *plan, FVM_ExecutionWorkScope &work, size_t &limit, const FVM_BitmapState *first_bitmap)
{
    border_ = first_bitmap ? FVM_PBJ_TEXTURE_ZERO : FVM_PBJ_TEXTURE_CLAMP;
    size_t count = 0;
    for (unsigned int index = 0; index < 256; ++index)
    {
        if (fvm_pbj_float_texture_channels(plan, index))
        {
            ++count;
        }
    }
    if (!count)
    {
        return first_bitmap ? FVM_UNSUPPORTED : FVM_OK;
    }
    if (count > limit / sizeof(Binding))
    {
        return FVM_OUT_OF_MEMORY;
    }
    limit -= count * sizeof(Binding);
    bindings_.resize(count);
    size_t offset = 0;
    const size_t records = fvm_pbj_record_count(program);
    for (size_t i = 0; i < records; ++i)
    {
        FVM_Result status = work.step();
        if (status != FVM_OK)
        {
            return status;
        }
        FVM_PbjParameterInfo param;
        status = fvm_pbj_parameter_info(program, i, &param);
        if (status == FVM_NOT_FOUND)
        {
            continue;
        }
        if (status != FVM_OK)
        {
            return status;
        }
        if (param.kind != FVM_PBJ_PARAMETER_TEXTURE)
        {
            continue;
        }
        if (offset >= count || param.texture_index >= 256 || indices_[param.texture_index] ||
            fvm_pbj_float_texture_channels(plan, param.texture_index) != param.texture_channels)
        {
            return FVM_INVALID_ARGUMENT;
        }
        if (first_bitmap && offset == 0 && param.texture_channels != 4)
        {
            return FVM_UNSUPPORTED;
        }
        status = capture_shader_texture(data, param, work, limit, bindings_[offset].cells,
            bindings_[offset].view, offset == 0 ? first_bitmap : 0);
        if (status != FVM_OK)
        {
            return status;
        }
        indices_[param.texture_index] = static_cast<unsigned short>(++offset);
    }
    return offset == count ? FVM_OK : FVM_INVALID_ARGUMENT;
}


/* EN/RU: See shader_job_texture.hpp. / См. shader_job_texture.hpp. */
FVM_Result ShaderTextures::sample(void *opaque, unsigned int image_index,
    FVM_PbjTextureFilter filter, float x, float y, float *result, size_t count)
{
    ShaderTextures &self = *static_cast<ShaderTextures *>(opaque);
    if (image_index >= 256 || !self.indices_[image_index])
    {
        return FVM_NOT_FOUND;
    }
    return fvm_pbj_texture_sample(&self.bindings_[self.indices_[image_index] - 1].view,
        x, y, filter, self.border_, result, count);
}
}
