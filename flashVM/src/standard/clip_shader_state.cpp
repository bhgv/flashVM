/* Copyright (c) 2026 bhgv
 * EN: Store and validate the portable layer's numeric PBJ snapshot.
 * RU: Хранить и проверять числовой снимок PBJ переносимого слоя.
 */
#include "clip_shader_state.hpp"
#include "base_state.hpp"
#include "movieclip_storage.hpp"
#include "../swf/retained_bytes.hpp"
#include "flashvm/pbj_info.h"
#include "flashvm/pbj_texture.h"
#include <cfloat>
#include <cstring>

namespace
{
using namespace fvm_movieclip_storage;

const unsigned long code_slot = 0;       /* EN: Managed counted block. / RU: Управляемый блок. */
const unsigned long first_uniform = 7;   /* EN: First flattened cell. / RU: Первая развёрнутая ячейка. */
const unsigned long textures_slot = first_uniform + FVM_PBJ_FLOAT_INPUTS; /* EN: Optional LE block. / RU: Необязательный LE-блок. */
const double signed_min = -2147483648.0;  /* EN: Int32 lower bound. / RU: Нижний предел Int32. */
const double signed_max = 2147483647.0;   /* EN: Int32 upper bound. / RU: Верхний предел Int32. */


/* EN: Read a finite numeric slot in the specified inclusive interval.
 * data is borrowed, index is the private field, value changes on success.
 * RU: Прочитать конечную числовую ячейку в заданном интервале.
 * data заимствован, index — закрытое поле, value меняется при успехе. */
bool take(const FVM_Object &data, unsigned long index, double low, double high, double &value)
{
    const Slots::const_iterator slot = data.indexed.find(index);
    if (slot == data.indexed.end() || slot->second.type != FVM_VALUE_NUMBER ||
        !(slot->second.number >= low && slot->second.number <= high))
    {
        return false;
    }
    value = slot->second.number;
    return true;
}

/* EN: Number of cells bounded by the remaining serialized budget.
 * RU: Число ячеек, ограниченное оставшимся бюджетом сериализации. */
bool texture_size(const FVM_DisplayShaderTexture &texture, size_t remaining, size_t &count)
{
    if (texture.index >= 256 || !texture.channels || texture.channels > 4 ||
        !texture.width || texture.width > FVM_PBJ_TEXTURE_MAX_EXTENT ||
        !texture.height || texture.height > FVM_PBJ_TEXTURE_MAX_EXTENT ||
        remaining < FVM_FILTER_TEXTURE_HEADER_BYTES ||
        texture.width > (remaining - FVM_FILTER_TEXTURE_HEADER_BYTES) / 4U /
            texture.channels / texture.height)
    {
        return false;
    }
    count = texture.width * texture.height * texture.channels;
    return true;
}


/* EN: LE binary32 and dimensions are independent of host byte order.
 * RU: LE binary32 и размеры не зависят от порядка байтов хоста. */
void put_word(unsigned char *out, uint32_t word)
{
    for (unsigned int i = 0; i < 4; ++i)
    {
        out[i] = static_cast<unsigned char>(word >> (8U * i));
    }
}


/* EN: Load one LE word. / RU: Прочитать одно LE-слово. */
uint32_t get_word(const unsigned char *in)
{
    uint32_t value = 0;
    for (unsigned int i = 0; i < 4; ++i)
    {
        value |= static_cast<uint32_t>(in[i]) << (8U * i);
    }
    return value;
}


/* [GC:] EN: Encode admitted secondary textures in wire order, without native
 * pointers, padding or host-endian values. No block for legacy single-source.
 * RU: Кодировать допущенные вторичные текстуры в порядке формата, без нативных
 * указателей, выравнивания и зависимого от хоста порядка байтов. Для одного источника блока нет. */
FVM_Result store_textures(FVM_Object &data, const FVM_DisplayFilter &spec)
{
    if (spec.shader_textures.empty())
    {
        return FVM_OK;
    }
    if (sizeof(float) != 4 || FLT_MANT_DIG != 24 || FLT_MAX_EXP != 128 || FLT_RADIX != 2)
    {
        return FVM_UNSUPPORTED;
    }
    const float one = 1.0f;
    uint32_t layout = 0;
    std::memcpy(&layout, &one, sizeof(layout));
    if (layout != 0x3f800000UL)
    {
        return FVM_UNSUPPORTED;
    }
    fvm_detail::vector<unsigned char> packed;
    for (size_t i = 0; i < spec.shader_textures.size(); ++i)
    {
        const FVM_DisplayShaderTexture &texture = spec.shader_textures[i];
        const size_t start = packed.size();
        packed.resize(start + FVM_FILTER_TEXTURE_HEADER_BYTES + texture.cells.size() * 4U);
        unsigned char *out = packed.begin() + start;
        out[0] = static_cast<unsigned char>(texture.index);
        out[1] = static_cast<unsigned char>(texture.channels);
        put_word(out + 2, static_cast<uint32_t>(texture.width));
        put_word(out + 6, static_cast<uint32_t>(texture.height));
        for (size_t j = 0; j < texture.cells.size(); ++j)
        {
            uint32_t word = 0;
            std::memcpy(&word, &texture.cells[j], 4U);
            put_word(out + FVM_FILTER_TEXTURE_HEADER_BYTES + j * 4U, word);
        }
    }
    return fvm_swf::store_block(data.owner, &data, textures_slot, packed.begin(), packed.size());
}


/* EN: Decode the optional bounded block, including exact finite cells and
 * signed zero. Entire spec is unpublished; the caller discards on failure.
 * RU: Разобрать необязательный ограниченный блок, включая точные конечные
 * ячейки и знаковый ноль. spec неопубликован; при отказе вызывающий его отбросит. */
FVM_Result restore_textures(const FVM_Value &block, FVM_DisplayFilter &spec, size_t remaining)
{
    fvm_detail::vector<unsigned char> packed;
    FVM_Result status = fvm_swf::load_block(block, remaining, packed);
    if (status != FVM_OK)
    {
        return status;
    }
    size_t offset = 0;
    bool seen[256] = {};
    seen[spec.shader_source] = true;
    while (offset < packed.size())
    {
        if (packed.size() - offset < FVM_FILTER_TEXTURE_HEADER_BYTES)
        {
            return FVM_INVALID_ARGUMENT;
        }
        const unsigned char *in = packed.begin() + offset;
        FVM_DisplayShaderTexture texture;
        texture.index = in[0];
        texture.channels = in[1];
        texture.width = get_word(in + 2);
        texture.height = get_word(in + 6);
        size_t count = 0;
        if (seen[texture.index] || !texture_size(texture, packed.size() - offset, count))
        {
            return FVM_INVALID_ARGUMENT;
        }
        seen[texture.index] = true;
        texture.cells.resize(count);
        for (size_t i = 0; i < count; ++i)
        {
            double value = 0;
            status = fvm_pbj_binary32_number(get_word(in + FVM_FILTER_TEXTURE_HEADER_BYTES + i * 4U), &value);
            if (status != FVM_OK)
            {
                return status;
            }
            texture.cells[i] = static_cast<float>(value);
        }
        offset += FVM_FILTER_TEXTURE_HEADER_BYTES + count * 4U;
        spec.shader_textures.push_back(texture);
    }
    return FVM_OK;
}

}


/* EN/RU: See clip_shader_state.hpp. / См. clip_shader_state.hpp. */
bool fvm_clip_shader_admit(const FVM_DisplayFilter &spec, size_t &used)
{
    if (spec.kind != FVM_FILTER_SHADER)
    {
        return true;
    }
    if (used > FVM_FILTER_MAX_LIST_BYTES || spec.shader_source >= 256 ||
        spec.shader_code.empty() || spec.shader_code.size() > FVM_FILTER_MAX_LIST_BYTES - used ||
        spec.shader_input.size() > FVM_PBJ_FLOAT_INPUTS ||
        spec.shader_input.size() > (FVM_FILTER_MAX_LIST_BYTES - used - spec.shader_code.size()) / sizeof(double))
    {
        return false;
    }
    size_t next = used + spec.shader_code.size() + spec.shader_input.size() * sizeof(double);
    bool seen[256] = {};
    seen[spec.shader_source] = true;
    if (spec.shader_textures.size() > 255)
    {
        return false;
    }
    for (size_t i = 0; i < spec.shader_textures.size(); ++i)
    {
        const FVM_DisplayShaderTexture &texture = spec.shader_textures[i];
        size_t count = 0;
        if (!texture_size(texture, FVM_FILTER_MAX_LIST_BYTES - next, count) ||
            seen[texture.index] || texture.cells.size() != count)
        {
            return false;
        }
        seen[texture.index] = true;
        for (size_t cell = 0; cell < count; ++cell)
        {
            if (!(texture.cells[cell] >= -FLT_MAX && texture.cells[cell] <= FLT_MAX))
            {
                return false;
            }
        }
        next += FVM_FILTER_TEXTURE_HEADER_BYTES + count * 4U;
    }
    used = next;
    return true;
}


/* [GC:] EN/RU: See clip_shader_state.hpp. / См. clip_shader_state.hpp. */
FVM_Result fvm_clip_shader_store(FVM_Object &data, const FVM_DisplayFilter &spec)
{
    size_t used = 0;
    if (!fvm_clip_shader_admit(spec, used))
    {
        return FVM_INVALID_ARGUMENT;
    }
    /* EN: Runtime graph encoding, not a compiled asset in source control.
     * RU: Кодирование графа во время исполнения, не бинарный ресурс в Git. */
    FVM_Result status = fvm_swf::store_block(data.owner, &data, code_slot,
        spec.shader_code.begin(), spec.shader_code.size());
    if (status != FVM_OK)
    {
        return status;
    }
    data.properties["pbj_filter"] = number(FVM_FILTER_SHADER);
    data.indexed[1] = number(spec.shader_extensions.left);
    data.indexed[2] = number(spec.shader_extensions.top);
    data.indexed[3] = number(spec.shader_extensions.right);
    data.indexed[4] = number(spec.shader_extensions.bottom);
    data.indexed[5] = number(spec.shader_coordinate == FVM_PBJ_GRID_NO_COORDINATE ?
        -1.0 : static_cast<double>(spec.shader_coordinate));
    data.indexed[6] = number(spec.shader_source);
    for (size_t i = 0; i < spec.shader_input.size(); ++i)
    {
        data.indexed[first_uniform + static_cast<unsigned long>(i)] = number(spec.shader_input[i]);
    }
    return store_textures(data, spec);
}


/* EN/RU: See clip_shader_state.hpp. / См. clip_shader_state.hpp. */
FVM_Result fvm_clip_shader_restore(const FVM_Object &data, FVM_DisplayFilter &spec)
{
    const Properties::const_iterator tag = data.properties.find("pbj_filter");
    const Slots::const_iterator code = data.indexed.find(code_slot);
    const Slots::const_iterator textures = data.indexed.find(textures_slot);
    const size_t slots = data.indexed.size() - (textures != data.indexed.end() ? 1U : 0U);
    if (tag == data.properties.end() || tag->second.type != FVM_VALUE_NUMBER ||
        tag->second.number != FVM_FILTER_SHADER || code == data.indexed.end() || slots < first_uniform ||
        slots - first_uniform > FVM_PBJ_FLOAT_INPUTS)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Result status = fvm_swf::load_block(code->second, FVM_FILTER_MAX_LIST_BYTES, spec.shader_code);
    if (status != FVM_OK)
    {
        return status;
    }
    int32_t *const margins[] = {&spec.shader_extensions.left, &spec.shader_extensions.top,
        &spec.shader_extensions.right, &spec.shader_extensions.bottom};
    for (unsigned long i = 0; i < 4; ++i)
    {
        double value = 0;
        if (!take(data, i + 1, signed_min, signed_max, value) ||
            static_cast<int32_t>(value) != value)
        {
            return FVM_INVALID_ARGUMENT;
        }
        *margins[i] = static_cast<int32_t>(value);
    }
    double coordinate = 0;
    double source = 0;
    const size_t count = slots - first_uniform;
    if (!take(data, 5, -1, FVM_PBJ_FLOAT_INPUTS, coordinate) ||
        static_cast<int>(coordinate) != coordinate ||
        (coordinate != -1 && coordinate + 2 > count) ||
        !take(data, 6, 0, 255, source) || static_cast<unsigned int>(source) != source)
    {
        return FVM_INVALID_ARGUMENT;
    }
    spec.shader_coordinate = coordinate == -1 ? FVM_PBJ_GRID_NO_COORDINATE : static_cast<size_t>(coordinate);
    spec.shader_source = static_cast<unsigned int>(source);
    for (unsigned long i = 0; i < count; ++i)
    {
        double cell = 0;
        if (!take(data, first_uniform + i, -FLT_MAX, FLT_MAX, cell))
        {
            return FVM_INVALID_ARGUMENT;
        }
        spec.shader_input.push_back(cell);
    }
    spec.kind = FVM_FILTER_SHADER;
    size_t used = 0;
    if (!fvm_clip_shader_admit(spec, used))
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (textures != data.indexed.end())
    {
        status = restore_textures(textures->second, spec, FVM_FILTER_MAX_LIST_BYTES - used);
        if (status != FVM_OK)
        {
            return status;
        }
    }
    used = 0;
    return fvm_clip_shader_admit(spec, used) ? FVM_OK : FVM_INVALID_ARGUMENT;
}
