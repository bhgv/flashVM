/* Copyright (c) 2026 bhgv
 * EN: Bounded mip residency and sparse-level selection, independent of provider.
 * RU: Ограниченный учёт mip и выбор разреженных уровней независимо от провайдера.
 */
#include "graphics_streaming.h"


/* EN: Intersect uploaded levels over all faces; the same resolution is then
 * available on every cube face, not just the face selected by a direction.
 * RU: Пересечь загруженные уровни всех граней; одинаковое разрешение
 * доступно для каждого направления куба, а не только выбранной грани. */
static unsigned int common_mask(const DeviceBuffer *entry)
{
    unsigned int face;
    unsigned int mask = entry->resident_levels[0];
    for (face = 1; face < entry->texture.faces; ++face)
    {
        mask &= entry->resident_levels[face];
    }
    return mask;
}


/* EN/RU: Contract/Договор — graphics_streaming.h. */
FVM_Result fvm_graphics_texture_enable_streaming(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle texture, unsigned int level)
{
    DeviceBuffer *entry = fvm_graphics_device_lookup(device, texture);
    unsigned int min_side;
    unsigned int i;
    if (!entry || !entry->texture.faces || !level || level >= entry->texture.levels ||
        entry->streaming_level)
    {
        return FVM_INVALID_ARGUMENT;
    }
    min_side = entry->texture.width < entry->texture.height ? entry->texture.width : entry->texture.height;
    for (i = 0; i < level && min_side > 1U; ++i)
    {
        min_side /= 2U;
    }
    if (i != level)
    {
        return FVM_INVALID_ARGUMENT;
    }
    entry->streaming_level = level;
    return FVM_OK;
}


/* EN/RU: Contract/Договор — graphics_streaming.h. */
void fvm_graphics_streaming_uploaded(DeviceBuffer *entry, unsigned int face,
    unsigned int first, unsigned int count)
{
    unsigned int level;
    if (entry->streaming_level)
    {
        for (level = first; level < first + count; ++level)
        {
            entry->resident_levels[face] |= 1U << level;
        }
    }
}


/* EN/RU: Contract/Договор — graphics_streaming.h. */
int fvm_graphics_streaming_ready(const DeviceBuffer *entry)
{
    return entry && (!entry->streaming_level ||
        (common_mask(entry) & ((1U << (entry->streaming_level + 1U)) - 1U)) != 0);
}


/* EN/RU: Contract/Договор — graphics_streaming.h. */
void fvm_graphics_streaming_levels(const DeviceBuffer *entry, FVM_GraphicsMipFilter mip,
    double lod, unsigned int *first, unsigned int *second, double *fraction)
{
    const unsigned int mask = common_mask(entry);
    const unsigned int absent = entry->texture.levels;
    const double requested = mip == FVM_GRAPHICS_MIP_NONE ? 0.0 : lod;
    unsigned int lower = absent;
    unsigned int upper = absent;
    unsigned int i;
    for (i = 0; i < entry->texture.levels; ++i)
    {
        if (mask & (1U << i))
        {
            if ((double)i <= requested)
            {
                lower = i;
            }
            if (upper == absent && (double)i >= requested)
            {
                upper = i;
            }
        }
    }
    if (lower == absent)
    {
        lower = upper;
    }
    if (upper == absent)
    {
        upper = lower;
    }
    if (mip != FVM_GRAPHICS_MIP_LINEAR && lower != upper)
    {
        lower = requested - lower < upper - requested ? lower : upper;
        upper = lower;
    }
    *first = lower;
    *second = upper;
    *fraction = lower == upper ? 0.0 : (requested - lower) / (upper - lower);
}
