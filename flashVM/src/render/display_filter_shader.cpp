/* Copyright (c) 2026 bhgv
 * EN: Replay a primary-source PBJ shader on a detached raster layer.
 * RU: Воспроизвести PBJ-шейдер с основным источником над независимым растровым слоем.
 */
#include "display_filter_pixels.hpp"
#include "flashvm/pbj_filter_textures.h"
#include <cstring>
#include <new>

namespace
{
/* EN: Own the decoder and compiled plan during the native replay.
 * RU: Владеть декодером и скомпилированным планом при нативном воспроизведении. */
struct FilterPlan
{
    FVM_Pbj *program;       /* EN: Decoder. / RU: Декодер. */
    FVM_PbjFloatPlan *plan; /* EN: CPU plan. / RU: CPU-план. */

    /* EN: Start without ownership. / RU: Начать без владения. */
    FilterPlan() : program(0), plan(0) {}

    /* EN: Release both allocations. / RU: Освободить оба выделения. */
    ~FilterPlan()
    {
        fvm_pbj_float_plan_destroy(plan);
        fvm_pbj_close(program);
    }

private:
    /* EN: Decoder/plan ownership is unique. / RU: Владение уникально. */
    FilterPlan(const FilterPlan &);
    FilterPlan &operator=(const FilterPlan &);
};


/* EN: Check a positive product and admit the corresponding scratch bytes.
 * RU: Проверить положительное произведение и допустить байты буфера. */
bool reserve(size_t width, size_t height, size_t element_bytes, size_t &available, size_t &bytes)
{
    if (!width || !height || !element_bytes || width > available / element_bytes / height)
    {
        return false;
    }
    bytes = width * height * element_bytes;
    available -= bytes;
    return true;
}
}


/* EN/RU: See display_filter_pixels.hpp. / См. display_filter_pixels.hpp. */
FVM_Result fvm_display_shader(FVM_RasterSurface &surface, const FVM_DisplayFilter &filter, size_t available,
    FVM_RasterShaderPoll *poll)
try
{
    if (!surface.pixels || !surface.width || !surface.height ||
        surface.width > 4096 || surface.height > 4096 ||
        surface.stride / 4 < surface.width ||
        surface.height > static_cast<size_t>(-1) / surface.stride ||
        filter.shader_code.empty() || filter.shader_code.size() > FVM_PBJ_MAX_BYTES ||
        filter.shader_input.size() > FVM_PBJ_FLOAT_INPUTS)
    {
        return FVM_INVALID_ARGUMENT;
    }
    /* EN: Use the current nonzero-alpha coverage as the source window in
     * raster coordinates. An empty layer has no finite filter domain.
     * RU: Использовать текущее ненулевое альфа-покрытие как окно источника
     * в координатах растра. Пустой слой не имеет конечной области фильтра. */
    const FVM_FilterRect bounds = fvm_filter_bounds(surface);
    if (bounds.left >= bounds.right || bounds.top >= bounds.bottom)
    {
        return FVM_OK;
    }

    FilterPlan decoded;
    const FVM_PbjPreparePoll prepare = poll && poll->prepare_callback ? FVM_RasterShaderPoll::prepare : 0;
    FVM_Result status = fvm_pbj_open_diagnostic_poll(filter.shader_code.begin(), filter.shader_code.size(),
        &decoded.program, 0, 0, prepare, poll);
    FVM_PbjFloatInfo info;
    if (status == FVM_OK)
    {
        status = fvm_pbj_number_plan_create_profile_poll(decoded.program,
            FVM_PBJ_NUMBER_SAMPLED | FVM_PBJ_NUMBER_ZERO_OUTPUT, &decoded.plan, &info, prepare, poll);
    }
    if (status != FVM_OK)
    {
        return status;
    }
    if (info.output_count < 3 || info.output_count > 4 ||
        fvm_pbj_float_texture_channels(decoded.plan, filter.shader_source) != 4 ||
        info.input_count != filter.shader_input.size())
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (filter.shader_textures.size() >= FVM_PBJ_TEXTURE_INDICES)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (filter.shader_textures.size() > available / sizeof(FVM_PbjFilterTextureBinding))
    {
        return FVM_OUT_OF_MEMORY;
    }
    available -= filter.shader_textures.size() * sizeof(FVM_PbjFilterTextureBinding);
    fvm_detail::vector<FVM_PbjFilterTextureBinding> bindings(filter.shader_textures.size());
    for (size_t i = 0; i < filter.shader_textures.size(); ++i)
    {
        const FVM_DisplayShaderTexture &texture = filter.shader_textures[i];
        bindings[i].index = texture.index;
        bindings[i].view.cells = texture.cells.begin();
        bindings[i].view.cell_count = texture.cells.size();
        bindings[i].view.width = texture.width;
        bindings[i].view.height = texture.height;
        bindings[i].view.channels = texture.channels;
    }
    FVM_PbjFilterTextureSet extra;
    status = fvm_pbj_filter_texture_set_init(decoded.plan, filter.shader_source,
        bindings.begin(), bindings.size(), &extra);
    if (status != FVM_OK)
    {
        return status;
    }

    FVM_RasterSurface source = {surface.pixels + bounds.top * surface.stride + bounds.left * 4U,
        bounds.right - bounds.left, bounds.bottom - bounds.top, surface.stride};
    const size_t source_bytes = (source.height - 1) * source.stride + source.width * 4U;
    FVM_PbjFilterGrid grid;
    status = fvm_pbj_filter_extended_grid(source.width, source.height, &filter.shader_extensions,
        surface.width, surface.height, bounds.left, bounds.top, &grid);
    if (status != FVM_OK)
    {
        return status;
    }
    size_t target_bytes = 0, texture_bytes = 0, output_bytes = 0;
    if (!reserve(surface.width, surface.height, 4, available, target_bytes) ||
        (grid.width && grid.height &&
            (!reserve(source.width, source.height, 4 * sizeof(float), available, texture_bytes) ||
             !reserve(grid.width, grid.height, info.output_count * sizeof(float), available, output_bytes))))
    {
        return FVM_OUT_OF_MEMORY;
    }
    /* EN: Start with a clear isolated plane so negative extensions remove old
     * coverage. Publish only after the C service completes the whole grid.
     * RU: Начать с прозрачного слоя, чтобы отрицательные поля убрали прежнее
     * покрытие. Опубликовать только после исполнения всей сетки C-сервисом. */
    fvm_detail::vector<unsigned char> target(target_bytes);
    fvm_detail::vector<float> texture(texture_bytes / sizeof(float));
    fvm_detail::vector<float> output(output_bytes / sizeof(float));
    std::memset(target.begin(), 0, target.size());
    FVM_RasterSurface dest = {target.begin(), surface.width, surface.height,
        static_cast<size_t>(surface.width) * 4U};
    FVM_PbjFilterRender request = {};
    request.plan = decoded.plan;
    request.input = filter.shader_input.begin();
    request.input_count = filter.shader_input.size();
    request.coordinate = filter.shader_coordinate;
    request.source_index = filter.shader_source;
    request.extensions = filter.shader_extensions;
    request.x = bounds.left;
    request.y = bounds.top;
    request.transparent = 1;
    request.extra = fvm_pbj_filter_texture_set_sample;
    request.extra_opaque = &extra;
    if (poll)
    {
        poll->operations = info.operation_count;
    }
    request.poll = poll ? FVM_RasterShaderPoll::sample : 0;
    request.poll_opaque = poll;
    status = fvm_pbj_filter_render_rgba8(&request, &source, source_bytes, &dest, target_bytes,
        texture.begin(), texture.size(), output.begin(), output.size());
    if (status == FVM_OK)
    {
        for (size_t row = 0; row < surface.height; ++row)
        {
            std::memcpy(surface.pixels + row * surface.stride, dest.pixels + row * dest.stride, dest.stride);
        }
    }
    return status;
}
catch (const std::bad_alloc &)
{
    return FVM_OUT_OF_MEMORY;
}
