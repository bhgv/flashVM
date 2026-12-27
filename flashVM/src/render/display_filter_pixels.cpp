/* Copyright (c) 2026 bhgv
 * EN: Dispatch ordered raster effects inside a detached Flash display layer.
 * RU: Последовательное выполнение фильтров внутри независимого слоя Flash.
 */
#include "display_filter_pixels.hpp"


/* EN/RU: See display_filter_pixels.hpp. / См. display_filter_pixels.hpp. */
FVM_FilterRect fvm_filter_bounds(const FVM_RasterSurface &surface)
{
    FVM_FilterRect bounds = {surface.width, surface.height, 0, 0};
    for (unsigned y = 0; y < surface.height; ++y)
    {
        const unsigned char *row = surface.pixels + y * surface.stride;
        for (unsigned x = 0; x < surface.width; ++x)
        {
            if (row[x * 4 + 3])
            {
                if (x < bounds.left)
                {
                    bounds.left = x;
                }
                if (y < bounds.top)
                {
                    bounds.top = y;
                }
                if (x >= bounds.right)
                {
                    bounds.right = x + 1;
                }
                bounds.bottom = y + 1;
            }
        }
    }
    return bounds;
}


/* EN/RU: See display_filter_pixels.hpp. / См. display_filter_pixels.hpp. */
FVM_FilterRect fvm_filter_expand(FVM_FilterRect bounds, const FVM_RasterSurface &surface,
    unsigned horizontal, unsigned vertical)
{
    bounds.left = bounds.left > horizontal ? bounds.left - horizontal : 0;
    bounds.top = bounds.top > vertical ? bounds.top - vertical : 0;
    bounds.right = horizontal < surface.width - bounds.right ? bounds.right + horizontal : surface.width;
    bounds.bottom = vertical < surface.height - bounds.bottom ? bounds.bottom + vertical : surface.height;
    return bounds;
}


/* EN/RU: See display_effects.hpp. / См. display_effects.hpp. */
FVM_Result FVM_RasterShaderPoll::sample(void *opaque, size_t completed, size_t total)
{
    FVM_RasterShaderPoll &poll = *static_cast<FVM_RasterShaderPoll *>(opaque);
    if (poll.status == FVM_OK && poll.sample_work)
    {
        poll.status = poll.sample_work(poll.opaque, completed, total, poll.operations);
    }
    if (poll.status == FVM_OK && poll.callback)
    {
        poll.status = poll.callback(poll.opaque, completed, total);
    }
    return poll.status;
}


/* EN/RU: See display_effects.hpp. / См. display_effects.hpp. */
FVM_Result FVM_RasterShaderPoll::prepare(void *opaque, FVM_PbjPrepareStage stage, size_t completed, size_t total)
{
    FVM_RasterShaderPoll &poll = *static_cast<FVM_RasterShaderPoll *>(opaque);
    if (poll.status == FVM_OK && poll.prepare_callback)
    {
        poll.status = poll.prepare_callback(poll.opaque, stage, completed, total);
    }
    return poll.status;
}


/* EN/RU: See display_effects.hpp. / См. display_effects.hpp. */
FVM_Result fvm_display_filters(FVM_RasterSurface &layer, const fvm_detail::vector<FVM_DisplayFilter> &filters,
    size_t available, const FVM_PathBounds *geometry, FVM_RasterShaderPoll *poll)
{
    for (size_t index = 0; index < filters.size(); ++index)
    {
        const FVM_DisplayFilter &filter = filters[index];
        const bool pointwise = filter.kind == FVM_FILTER_CONVOLUTION || filter.kind == FVM_FILTER_COLOR_MATRIX;
        FVM_Result result = filter.kind == FVM_FILTER_SHADER ?
            fvm_display_shader(layer, filter, available, poll) :
            filter.kind == FVM_FILTER_DISPLACEMENT ?
            fvm_display_displace(layer, filter, available, geometry) :
            pointwise ? fvm_display_adjust(layer, filter, available) : fvm_display_shade(layer, filter, available);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    return FVM_OK;
}
