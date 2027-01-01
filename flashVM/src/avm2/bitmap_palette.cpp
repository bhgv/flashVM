/* Copyright (c) 2026 bhgv
 * [GC:] EN: Resolve AS3 color tables and remap a snapshot of the clipped source pixels.
 * RU: Преобразовать таблицы цветов AS3 и обработать снимок обрезанного источника.
 */
#include "bitmap.hpp"
#include "activation.hpp"
#include "bitmap_palette.hpp"
#include "host_bindings.hpp"
#include "../standard/bitmap_region.hpp"
#include "flashvm/stage.h"
#include <cstring>

namespace fvm_avm2
{
namespace
{
const unsigned int PaletteWidth = FVM_AVM2_BITMAP_CHANNEL_MAX + 1U; /* Lookup entries per byte. */
const unsigned int Channels = FVM_AVM2_BITMAP_CHANNELS; /* Channels in a native RGBA pixel. */
const unsigned int Alpha = FVM_AVM2_BITMAP_ALPHA_INDEX; /* Byte storing alpha in RGBA. */
const unsigned int ChannelShift[Channels] = {16, 8, 0, 24}; /* RGBA components' positions in ARGB. */
const size_t FirstTable = 3; /* First optional parameter, following source, area and destination. */
const unsigned int BitmapError = 2015; /* Flash Player invalid BitmapData argument. */


/* EN: Sum palette entries into an ARGB word and encode a destination RGBA pixel.
 * RU: Сложить вклады таблиц в слово ARGB и записать пиксель RGBA. */
void remap_pixel(const unsigned char *source, unsigned char *destination, const BitmapColorTable *tables, bool transparent)
{
    unsigned char rgba[Channels];
    std::memcpy(rgba, source, sizeof(rgba));
    bitmap_flash_rgb(rgba);
    uint32_t color = 0;
    for (unsigned int channel = 0; channel < Channels; ++channel)
    {
        color += tables[channel][rgba[channel]];
    }
    for (unsigned int channel = 0; channel < Channels; ++channel)
    {
        destination[channel] = static_cast<unsigned char>(color >> ChannelShift[channel]);
    }
    if (!transparent)
    {
        destination[Alpha] = FVM_AVM2_BITMAP_CHANNEL_MAX;
    }
    bitmap_flash_rgb(destination);
}
}


/* EN/RU: See bitmap_palette.hpp. / См. bitmap_palette.hpp. */
void bitmap_identity_table(unsigned channel, uint32_t *table)
{
    for (unsigned i = 0; i < PaletteWidth; ++i)
    {
        table[i] = static_cast<uint32_t>(i) << ChannelShift[channel];
    }
}


/* [GC:] EN/RU: See bitmap.hpp. / См. bitmap.hpp. */
FVM_Result BitmapOperation::read_palette(const FVM_Value &array, unsigned int channel, uint32_t *table)
{
    if (array.type == FVM_VALUE_NULL || array.type == FVM_VALUE_UNDEFINED)
    {
        bitmap_identity_table(channel, table);
        return FVM_OK;
    }
    unsigned long length = 0;
    FVM_Result result = frame_.array_scan_length(array, length);
    const unsigned long entries = length < PaletteWidth ? length : PaletteWidth;
    fvm_detail::vector<FVM_Value> values(1);
    FVM_ValueVectorRootScope entry_root(frame_.script_.context, values);
    FVM_Value &value = values[0];
    for (unsigned long i = 0; result == FVM_OK && i < entries; ++i)
    {
        result = frame_.script_.work.step();
        if (result == FVM_OK)
        {
            result = frame_.array_scan_element(array, i, value);
        }
        if (result == FVM_OK)
        {
            result = frame_.coerce_operand(value, UIntType, FVM_AVM2_NO_CLASS);
        }
        if (result == FVM_OK)
        {
            table[i] = static_cast<uint32_t>(value.number);
        }
    }
    return result;
}


/* [GC:] EN/RU: See bitmap.hpp. / См. bitmap.hpp. */
FVM_Result BitmapOperation::palette_map(FVM_Object &target, size_t count, const FVM_Value *args, FVM_Value &out)
{
    Script &script = frame_.script_;
    FVM_Context *context = script.context;
    fvm_value_undefined(&out);
    FVM_BitmapRegion region;
    FVM_Result result = fvm_bitmap_region_read(context, static_cast<unsigned int>(count), args, region);
    BitmapPalette tables = {{0}};
    const unsigned long limit = context->runtime->config.memory_limit_bytes;
    if (result != FVM_OK || (limit && sizeof(tables) > limit))
    {
        return result == FVM_OK ? FVM_OUT_OF_MEMORY : result;
    }
    FVM_Value omitted;
    fvm_value_undefined(&omitted);
    for (unsigned int channel = 0; result == FVM_OK && channel < Channels; ++channel)
    {
        const size_t index = FirstTable + channel;
        result = read_palette(index < count ? args[index] : omitted, channel, tables[channel]);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_BitmapState *destination = 0, *source = 0;
    result = fvm_bitmap_region_clip(&target, region, destination, source);
    if (result != FVM_OK)
    {
        return raise_error(context, NativeArgumentError, "Invalid BitmapData", BitmapError);
    }
    return bitmap_remap(script.work, target, *destination, *source, region, tables, limit);
}


/* [GC:] EN/RU: See bitmap_palette.hpp. / См. bitmap_palette.hpp. */
FVM_Result bitmap_remap(FVM_ExecutionWorkScope &work, FVM_Object &target, FVM_BitmapState &destination,
    const FVM_BitmapState &source, const FVM_BitmapRegion &region, const BitmapPalette &tables, size_t limit)
{
    FVM_Result result = FVM_OK;
    if (!region.width || !region.height)
    {
        return FVM_OK;
    }
    const size_t area = static_cast<size_t>(region.width) * region.height;
    if (limit && (limit < sizeof(tables) || area > (limit - sizeof(tables)) / Channels))
    {
        return FVM_OUT_OF_MEMORY;
    }
    for (size_t i = 0; i < area; i += FVM_AVM2_BITMAP_COLOR_WORK_PIXELS)
    {
        result = work.step();
        if (result != FVM_OK)
        {
            return result;
        }
    }
    fvm_detail::vector<unsigned char> snapshot;
    result = fvm_bitmap_region_snapshot(target.owner, region, &source, snapshot);
    if (result != FVM_OK)
    {
        return result;
    }
    for (unsigned int y = 0; y < region.height; ++y)
    {
        const unsigned char *input = snapshot.begin() + static_cast<size_t>(y) * region.width * Channels;
        unsigned char *output = destination.pixels.begin() +
            (static_cast<size_t>(region.dy + y) * destination.width + region.dx) * Channels;
        for (unsigned int x = 0; x < region.width; ++x, input += Channels, output += Channels)
        {
            remap_pixel(input, output, tables, destination.transparent);
        }
    }
    return fvm_bitmap_publish_write(target);
}
}
