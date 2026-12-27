/* Copyright (c) 2026 bhgv
 * EN: Native detached ShaderFilter raster layer, extent and cache regression.
 * RU: Регрессия независимого растрового слоя ShaderFilter, размеров и кэша.
 */
#include "../src/render/display_filter_pixels.hpp"
#include "../src/render/movie_raster.hpp"
#include "../src/render/movie_raster_cache.hpp"
#include "../src/standard/clip_filter_state.hpp"
#include "../src/standard/movieclip_effects.hpp"
#include "../src/core/execution_work_scope.hpp"
#include "../src/core/object_root_scope.hpp"
#include "../src/standard/movieclip_storage.hpp"
#include "flashvm/gc.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace
{
/* EN: Stop on a failed invariant. / RU: Завершить тест при нарушении условия. */
void expect(bool success, const char *description)
{
    if (!success)
    {
        std::fprintf(stderr, "display shader: %s\n", description);
        std::exit(EXIT_FAILURE);
    }
}


/* EN: Create an original nearest-sample shader, optionally force opaque alpha.
 * RU: Создать оригинальный шейдер ближайшей выборки, при необходимости
 * принудительно установить полную альфу. */
FVM_DisplayFilter shader(bool alpha)
{
    const unsigned char code[] = {
        FVM_PBJ_OP_VERSION, 1, 0, 0, 0,
        FVM_PBJ_OP_PARAMETER, 1, 2, 0, 0, 12, '_', 'O', 'u', 't', 'C', 'o', 'o', 'r', 'd', 0,
        FVM_PBJ_OP_PARAMETER, 2, 4, 1, 0, 15, 'o', 'u', 't', 0,
        FVM_PBJ_OP_TEXTURE, 7, 4, 's', 'r', 'c', 0,
        FVM_PBJ_OP_SAMPLE_NEAREST, 1, 0, 0xf0, 0, 0, 0x10, 7
    };
    const unsigned char opaque[] = {FVM_PBJ_OP_LOAD, 1, 0, 0x10, 0x3f, 0x80, 0, 0};
    FVM_DisplayFilter filter;
    filter.kind = FVM_FILTER_SHADER;
    filter.shader_code.assign(code, code + sizeof(code));
    if (alpha)
    {
        for (size_t i = 0; i < sizeof(opaque); ++i)
        {
            filter.shader_code.push_back(opaque[i]);
        }
    }
    filter.shader_input.resize(2);
    filter.shader_coordinate = 0;
    filter.shader_source = 7;
    filter.shader_extensions.left = 1;
    filter.shader_extensions.right = 2;
    return filter;
}


/* EN: Build a program sampling a secondary RGBA source, not the primary.
 * RU: Построить программу выборки вторичного RGBA, а не основного. */
FVM_DisplayFilter secondary_shader(float red, float blue)
{
    FVM_DisplayFilter filter = shader(false);
    const unsigned char texture[] = {FVM_PBJ_OP_TEXTURE, 2, 4, 's', 'e', 'c', 0};
    const unsigned char sample[] = {FVM_PBJ_OP_SAMPLE_NEAREST, 1, 0, 0xf0, 0, 0, 0x10, 2};
    const size_t declarations = filter.shader_code.size() - sizeof(sample);
    filter.shader_code.resize(declarations);
    for (size_t i = 0; i < sizeof(texture); ++i)
    {
        filter.shader_code.push_back(texture[i]);
    }
    for (size_t i = 0; i < sizeof(sample); ++i)
    {
        filter.shader_code.push_back(sample[i]);
    }
    FVM_DisplayShaderTexture binding;
    binding.index = 2;
    binding.width = binding.height = 1;
    binding.channels = 4;
    const float cells[] = {red, 0, blue, 1};
    binding.cells.assign(cells, cells + 4);
    filter.shader_textures.push_back(binding);
    return filter;
}


/* EN: Sample detached secondary cells, reject mismatched or missing binding
 * before changing the isolated surface, preserve its pitch and failure state.
 * RU: Выбирать независимые вторичные ячейки, отвергать неверную или отсутствующую
 * привязку до изменения слоя, сохранять шаг и прежнее состояние при отказе. */
void secondary_layer()
{
    unsigned char pixels[18] = {0, 0, 0, 0, 0, 255, 0, 255, 0, 0, 0, 0,
        0, 0, 0, 0, 77, 77};
    unsigned char before[18];
    std::memcpy(before, pixels, sizeof(pixels));
    FVM_RasterSurface surface = {pixels, 4, 1, 18};
    FVM_DisplayFilter filter = secondary_shader(1, 0);
    FVM_DisplayFilter invalid = filter;
    invalid.shader_textures.clear();
    expect(fvm_display_shader(surface, invalid, 2048) == FVM_INVALID_ARGUMENT &&
        !std::memcmp(pixels, before, sizeof(pixels)), "missing secondary preserves layer");
    invalid = filter;
    invalid.shader_textures[0].channels = 3;
    expect(fvm_display_shader(surface, invalid, 2048) == FVM_INVALID_ARGUMENT &&
        !std::memcmp(pixels, before, sizeof(pixels)), "wrong secondary channels preserve layer");
    expect(fvm_display_shader(surface, filter, 2048) == FVM_OK &&
        pixels[4] == 255 && !pixels[5] && !pixels[6] && pixels[7] == 255 &&
        !pixels[3] && !pixels[11] && !pixels[15] && pixels[16] == 77,
        "secondary sampling replaces primary, zero border and padding preserved");
}


/* EN: Check padding, growth, negative crop and rejection without publication.
 * RU: Проверить заполнение строк, рост, отрицательную обрезку и отказ без публикации. */
void layer()
{
    unsigned char pixels[44];
    std::memset(pixels, 0, sizeof(pixels));
    pixels[20] = pixels[21] = pixels[42] = pixels[43] = 77;
    pixels[8] = pixels[11] = 255;
    FVM_RasterSurface surface = {pixels, 5, 2, 22};
    FVM_DisplayFilter filter = shader(true);
    unsigned char original[44];
    std::memcpy(original, pixels, sizeof(pixels));
    expect(fvm_display_shader(surface, filter, 1) == FVM_OUT_OF_MEMORY &&
        !std::memcmp(original, pixels, sizeof(pixels)), "scratch refusal preserves surface");
    expect(fvm_display_shader(surface, filter, 1024) == FVM_OK &&
        pixels[3] == 0 && pixels[7] == 255 && pixels[8] == 255 && pixels[11] == 255 &&
        pixels[15] == 255 && pixels[19] == 255 && pixels[20] == 77 && pixels[43] == 77,
        "asymmetric extension expands isolated pixels and preserves padding");
    filter = shader(false);
    filter.shader_extensions.left = -1;
    filter.shader_extensions.right = -2;
    expect(fvm_display_shader(surface, filter, 1024) == FVM_OK &&
        !pixels[7] && pixels[8] == 255 && pixels[11] == 255 && !pixels[15] && !pixels[19],
        "negative extent clears cropped old pixels");
    filter.shader_extensions.left = -2;
    expect(fvm_display_shader(surface, filter, 1024) == FVM_OK && !pixels[11] &&
        pixels[20] == 77, "empty extent clears layer, not padding");
}


/* [GC:] EN: Round-trip a portable owner record. Check exact numeric fields,
 * independence from the source vector, malformed slots and aggregate budget.
 * context belongs to the calling thread and remains alive for this function.
 * RU: Сохранить и прочитать переносимую запись владельца. Проверить точные поля,
 * независимость от исходного вектора, ошибочные ячейки и общий лимит.
 * context принадлежит вызывающему потоку и жив в течение вызова. */
void scene_record(FVM_Context *context)
{
    using namespace fvm_movieclip_storage;
    FVM_DisplayFilter filter = shader(false);
    filter.shader_extensions.left = -2147483647 - 1;
    filter.shader_extensions.right = 2147483647;
    filter.shader_input[1] = 0.125;
    fvm_detail::vector<FVM_DisplayFilter> values;
    values.push_back(filter);
    FVM_Object *maps[FVM_FILTER_MAX_COUNT] = {0};
    FVM_Value saved;
    expect(fvm_clip_filter_store(context, values, maps, saved) == FVM_OK, "store shader record");
    FVM_ObjectRootScope root(context, saved.object);
    values[0].shader_code.clear();
    values[0].shader_input[1] = 3.0;
    expect(fvm_gc_collect(context, 0) == FVM_OK, "collect with rooted portable shader record");
    fvm_detail::vector<FVM_DisplayFilter> restored;
    expect(fvm_clip_filter_restore(saved.object, restored, maps) == FVM_OK && restored.size() == 1 &&
        restored[0].shader_code.size() == filter.shader_code.size() &&
        !std::memcmp(restored[0].shader_code.begin(), filter.shader_code.begin(), filter.shader_code.size()) &&
        restored[0].shader_input[1] == 0.125 && restored[0].shader_coordinate == 0 &&
        restored[0].shader_source == 7 &&
        restored[0].shader_extensions.left == filter.shader_extensions.left &&
        restored[0].shader_extensions.right == filter.shader_extensions.right,
        "round-trip exact independent PBJ record");
    FVM_Object *record = saved.object->indexed.find(0)->second.object;
    record->indexed[5] = number(1);
    restored.clear();
    expect(fvm_clip_filter_restore(saved.object, restored, maps) == FVM_INVALID_ARGUMENT,
        "reject truncated coordinate pair in restored record");
    record->indexed[5] = number(0);
    record->indexed[6] = number(7.5);
    expect(fvm_clip_filter_restore(saved.object, restored, maps) == FVM_INVALID_ARGUMENT,
        "reject fractional source index");
    filter.shader_code.resize(FVM_FILTER_MAX_LIST_BYTES / 2);
    values.clear();
    values.push_back(filter);
    values.push_back(filter);
    FVM_Value rejected = number(17);
    expect(fvm_clip_filter_store(context, values, maps, rejected) == FVM_OUT_OF_MEMORY &&
        rejected.type == FVM_VALUE_NUMBER && rejected.number == 17, "aggregate budget before publication");
}


/* [GC:] EN: Round-trip packed secondary textures through a portable record.
 * Test exact cell bits including signed zero and reject malformed shape/index.
 * RU: Сохранить и прочитать упакованные вторичные текстуры переносимой записи.
 * Проверить точные биты, включая знаковый ноль, и отказ неверного размера/индекса. */
void secondary_record(FVM_Context *context)
{
    using namespace fvm_movieclip_storage;
    FVM_DisplayFilter filter = secondary_shader(1, 0);
    filter.shader_textures[0].cells[1] = -0.0f;
    fvm_detail::vector<FVM_DisplayFilter> values;
    values.push_back(filter);
    FVM_Object *maps[FVM_FILTER_MAX_COUNT] = {0};
    FVM_Value saved;
    expect(fvm_clip_filter_store(context, values, maps, saved) == FVM_OK, "store secondary record");
    FVM_ObjectRootScope root(context, saved.object);
    values[0].shader_textures[0].cells[0] = 0;
    expect(fvm_gc_collect(context, 0) == FVM_OK, "GC with stored texture");
    fvm_detail::vector<FVM_DisplayFilter> restored;
    expect(fvm_clip_filter_restore(saved.object, restored, maps) == FVM_OK &&
        restored.size() == 1 && restored[0].shader_textures.size() == 1 &&
        restored[0].shader_textures[0].index == 2 &&
        restored[0].shader_textures[0].channels == 4 &&
        restored[0].shader_textures[0].width == 1 &&
        !std::memcmp(restored[0].shader_textures[0].cells.begin(),
            filter.shader_textures[0].cells.begin(), 4 * sizeof(float)), "exact secondary cells");
    FVM_Object *record = saved.object->indexed.find(0)->second.object;
    const unsigned long slot = 7 + FVM_PBJ_FLOAT_INPUTS;
    const FVM_Value original = record->indexed.find(slot)->second;
    FVM_Value malformed;
    fvm_value_string(&malformed, "070401000000010000000000803f00000000000000000000803f");
    record->indexed[slot] = malformed;
    restored.clear();
    expect(fvm_clip_filter_restore(saved.object, restored, maps) == FVM_INVALID_ARGUMENT,
        "reject primary as secondary");
    record->indexed[slot] = original;
    filter.shader_textures[0].width = 2;
    values[0] = filter;
    FVM_Value rejected = number(19);
    expect(fvm_clip_filter_store(context, values, maps, rejected) == FVM_OUT_OF_MEMORY &&
        rejected.number == 19, "invalid dimensions before publication");
    filter.shader_textures[0].width = FVM_FILTER_MAX_LIST_BYTES;
    filter.shader_textures[0].cells.resize(FVM_FILTER_MAX_LIST_BYTES * 4U);
    values[0] = filter;
    expect(fvm_clip_filter_store(context, values, maps, rejected) == FVM_OUT_OF_MEMORY &&
        rejected.number == 19, "packed cell budget before publication");
}


#if !defined(NO_GRAPHICS)
/* EN: Build a filled one-pixel rectangle at an explicit horizontal location.
 * RU: Создать прямоугольник в один пиксель с заданной горизонтальной координатой. */
FVM_Path *pixel_path(double x)
{
    FVM_Path *path = 0;
    expect(fvm_path_create(&path) == FVM_OK, "create rectangle");
    const double points[4][2] = {{x, 1}, {x + 1, 1}, {x + 1, 2}, {x, 2}};
    FVM_PathCommand command;
    std::memset(&command, 0, sizeof(command));
    for (unsigned int i = 0; i < 4; ++i)
    {
        command.verb = i ? FVM_PATH_LINE : FVM_PATH_MOVE;
        command.x[0] = points[i][0];
        command.y[0] = points[i][1];
        expect(fvm_path_add(path, &command) == FVM_OK, "add rectangle vertex");
    }
    command.verb = FVM_PATH_CLOSE;
    expect(fvm_path_add(path, &command) == FVM_OK, "close rectangle");
    return path;
}


/* EN: Observe per-shader output progress and deliberately refuse one sample.
 * RU: Наблюдать ход выхода шейдера и намеренно отклонить один отсчёт. */
struct PollProbe
{
    size_t calls;
    size_t fail_at;
    size_t total;
    FVM_Result failure;
};


FVM_Result poll_probe(void *opaque, size_t completed, size_t total)
{
    PollProbe &probe = *static_cast<PollProbe *>(opaque);
    if (completed != probe.calls || completed >= total)
    {
        return FVM_INVALID_ARGUMENT;
    }
    probe.total = total;
    ++probe.calls;
    return completed == probe.fail_at ? probe.failure : FVM_OK;
}


/* EN: Refusal after earlier paints leaves the caller's whole frame intact.
 * A completed cache hit performs no shader work. Owner replay uses the same
 * sample boundary and shares its existing instruction work budget.
 * RU: Отказ после ранних команд сохраняет весь растр вызывающего.
 * Попадание готового кэша не исполняет шейдер. Владелец использует тот же
 * рубеж отсчёта и общий существующий бюджет исполнения. */
void polled_recording(FVM_Context *context)
{
    const FVM_RasterColor transparent = {0, 0, 0, 0};
    const FVM_RasterColor red = {255, 0, 0, 255};
    FVM_Path *path = pixel_path(1);
    FVM_RasterCache *cache = fvm_raster_cache_create(0);
    FVM_MovieRaster *owner = fvm_movie_raster_create(6, 3, transparent);
    FVM_MovieRaster *group = 0;
    fvm_detail::vector<FVM_DisplayFilter> filters;
    filters.push_back(shader(true));
    expect(owner && cache &&
        fvm_movie_raster_path(owner, path, red, 0, 0, false) == FVM_OK &&
        fvm_movie_raster_effect(owner, FVM_BLEND_NORMAL, filters, &group, cache, false) == FVM_OK &&
        fvm_movie_raster_path(group, path, red, 0, 0, false) == FVM_OK, "record polled frame");
    unsigned char pixels[84], original[84], expected[84];
    std::memset(pixels, 77, sizeof(pixels));
    std::memcpy(original, pixels, sizeof(pixels));
    FVM_RasterSurface target = {pixels, 6, 3, 28};
    PollProbe probe = {0, 3, 0, FVM_OUT_OF_MEMORY};
    expect(fvm_movie_raster_draw_shader_poll(owner, &target, 4096, poll_probe, &probe) == FVM_OUT_OF_MEMORY &&
        probe.calls == 4 && probe.total == 4 && !std::memcmp(pixels, original, sizeof(pixels)),
        "last sample refusal preserves full destination and padding");
    probe.calls = 0;
    expect(fvm_movie_raster_draw_shader_poll(owner, &target, 1, poll_probe, &probe) == FVM_OUT_OF_MEMORY &&
        probe.calls == 0 && !std::memcmp(pixels, original, sizeof(pixels)), "frame budget before paint");
    probe.fail_at = 9;
    expect(fvm_movie_raster_draw_shader_poll(owner, &target, 4096, poll_probe, &probe) == FVM_OK &&
        probe.calls == 4 && pixels[24] == 77 && pixels[52] == 77 && pixels[80] == 77,
        "success with all sample polls and untouched padding");
    std::memcpy(expected, pixels, sizeof(pixels));
    std::memset(pixels, 77, sizeof(pixels));
    probe.calls = 0;
    probe.fail_at = 0;
    expect(fvm_movie_raster_draw_shader_poll(owner, &target, 4096, poll_probe, &probe) == FVM_OK &&
        probe.calls == 0 && !std::memcmp(pixels, expected, sizeof(pixels)), "cache hit performs no samples");
    fvm_movie_raster_destroy(owner);
    fvm_raster_cache_release(cache);

    owner = fvm_movie_raster_create(6, 3, transparent);
    group = 0;
    filters.clear();
    filters.push_back(shader(true));
    expect(owner && fvm_movie_raster_effect(owner, FVM_BLEND_NORMAL, filters, &group, 0, false) == FVM_OK &&
        fvm_movie_raster_path(group, path, red, 0, 0, false) == FVM_OK, "record owner-local shader");
    std::memcpy(pixels, original, sizeof(pixels));
    const unsigned long limit = context->runtime->config.instruction_limit;
    context->runtime->config.instruction_limit = 2;
    {
        FVM_ExecutionWorkScope outer(context);
        expect(outer.step() == FVM_OK, "begin shared owner work");
        expect(fvm_movieclip_composite_owner(context, owner, &target) == FVM_ERROR &&
            context->avm1_steps == 2 && !std::memcmp(pixels, original, sizeof(pixels)),
            "owner preparation shares outer charge and protects isolated layer");
    }
    /* EN: Six records twice + six compile + two eligibility + four samples
     * of three units, plus one outer unit = 33. / RU: 6*2+6+2+4*3+1=33. */
    for (unsigned long budget = 32; budget <= 33; ++budget)
    {
        context->runtime->config.instruction_limit = budget;
        FVM_ExecutionWorkScope outer(context);
        expect(outer.step() == FVM_OK, "charge outside shader");
        expect(fvm_movieclip_composite_owner(context, owner, &target) == (budget == 32 ? FVM_ERROR : FVM_OK) &&
            context->avm1_steps == budget && (budget == 32 ? !std::memcmp(pixels, original, sizeof(pixels)) :
            pixels[28 + 7] == 255), "owner preparation and decoded operations charged exactly");
    }
    context->runtime->config.instruction_limit = limit;
    fvm_movie_raster_destroy(owner);
    fvm_path_destroy(path);
}


/* EN: Replay an offscreen source with an extended visible filter and verify
 * cache reuse and invalidation on modified shader bytes.
 * RU: Воспроизвести источник за экраном с видимым расширенным фильтром,
 * проверить попадание кэша и инвалидирование при изменении PBJ. */
void recording()
{
    const FVM_RasterColor transparent = {0, 0, 0, 0};
    const FVM_RasterColor red = {255, 0, 0, 255};
    FVM_Path *path = pixel_path(-1);
    FVM_RasterCache *cache = fvm_raster_cache_create(0);
    expect(cache != 0, "create raster cache");
    unsigned char pixels[4 * 3 * 4];
    FVM_RasterSurface surface = {pixels, 4, 3, 16};
    for (unsigned int pass = 0; pass < 3; ++pass)
    {
        FVM_MovieRaster *owner = fvm_movie_raster_create(4, 3, transparent);
        FVM_MovieRaster *group = 0;
        fvm_detail::vector<FVM_DisplayFilter> filters;
        filters.push_back(shader(pass != 2));
        expect(owner && fvm_movie_raster_effect(owner, FVM_BLEND_NORMAL, filters,
            &group, cache, false) == FVM_OK &&
            fvm_movie_raster_path(group, path, red, 0, 0, false) == FVM_OK &&
            fvm_movie_raster_draw(owner, &surface) == FVM_OK, "replay detached shader group");
        expect(pixels[19] == (pass == 2 ? 0 : 255) &&
            pixels[23] == (pass == 2 ? 0 : 255) && !pixels[27],
            "offscreen source expands into viewport, changed code invalidates cache");
        expect(fvm_raster_cache_hits(cache) == (pass ? 1UL : 0UL), "cache identity includes shader bytes");
        fvm_movie_raster_destroy(owner);
    }
    /* EN: The same shader bytes and uniforms must miss the cache when only
     * independent texture pixels change. The earlier red entry is reusable.
     * RU: Те же байты и параметры должны дать промах при изменении лишь
     * независимых пикселей текстуры. Прежняя красная запись переиспользуется. */
    FVM_Path *visible = pixel_path(1);
    const unsigned long hits = fvm_raster_cache_hits(cache);
    for (unsigned int pass = 0; pass < 3; ++pass)
    {
        const bool blue = pass == 1;
        FVM_MovieRaster *owner = fvm_movie_raster_create(4, 3, transparent);
        FVM_MovieRaster *group = 0;
        fvm_detail::vector<FVM_DisplayFilter> filters;
        filters.push_back(secondary_shader(blue ? 0 : 1, blue ? 1 : 0));
        expect(owner && fvm_movie_raster_effect(owner, FVM_BLEND_NORMAL, filters,
            &group, cache, false) == FVM_OK &&
            fvm_movie_raster_path(group, visible, red, 0, 0, false) == FVM_OK &&
            fvm_movie_raster_draw(owner, &surface) == FVM_OK &&
            pixels[20] == (blue ? 0 : 255) && pixels[22] == (blue ? 255 : 0) &&
            pixels[23] == 255, "same PBJ, changed extra texture changes pixels");
        expect(fvm_raster_cache_hits(cache) == hits + (pass == 2 ? 1UL : 0UL),
            "cache identity includes detached texture bytes");
        fvm_movie_raster_destroy(owner);
    }
    fvm_path_destroy(visible);
    /* EN: Account for exact owned texture cells when recording. Invalid
     * binding count must not transfer the list or spend the owner's budget.
     * RU: Учесть точные собственные ячейки при записи. При неверном числе
     * привязок не передавать список и не расходовать бюджет владельца. */
    size_t charges[2];
    for (size_t pass = 0; pass < 2; ++pass)
    {
        FVM_MovieRaster *owner = fvm_movie_raster_create(4, 3, transparent);
        FVM_MovieRaster *group = 0;
        fvm_detail::vector<FVM_DisplayFilter> filters;
        filters.push_back(secondary_shader(1, 0));
        filters[0].shader_textures[0].width = pass + 1;
        filters[0].shader_textures[0].cells.resize((pass + 1) * 4U);
        expect(owner != 0, "create texture budget owner");
        const size_t before = fvm_movie_raster_available(owner);
        expect(fvm_movie_raster_effect(owner, FVM_BLEND_NORMAL, filters, &group, 0, false) == FVM_OK,
            "record actual texture payload");
        charges[pass] = before - fvm_movie_raster_available(owner);
        fvm_movie_raster_destroy(owner);
    }
    expect(charges[1] == charges[0] + 4U * sizeof(float), "record budget includes packed texture cells");
    FVM_MovieRaster *refused = fvm_movie_raster_create(4, 3, transparent);
    FVM_MovieRaster *refused_group = 0;
    fvm_detail::vector<FVM_DisplayFilter> excessive;
    excessive.push_back(secondary_shader(1, 0));
    excessive[0].shader_textures.resize(256);
    expect(refused != 0, "create refusal budget owner");
    const size_t before = fvm_movie_raster_available(refused);
    expect(fvm_movie_raster_effect(refused, FVM_BLEND_NORMAL, excessive, &refused_group, 0, false) == FVM_OUT_OF_MEMORY &&
        !refused_group && excessive.size() == 1 && fvm_movie_raster_available(refused) == before,
        "oversized texture descriptor count leaves list and recording unchanged");
    fvm_movie_raster_destroy(refused);
    /* EN: A required oversized work plane must not silently use the viewport.
     * RU: Слишком большой обязательный слой не должен подменяться окном. */
    FVM_MovieRaster *owner = fvm_movie_raster_create(4, 3, transparent);
    FVM_MovieRaster *group = 0;
    fvm_detail::vector<FVM_DisplayFilter> oversized;
    FVM_DisplayFilter large = shader(true);
    large.shader_extensions.right = 5000;
    oversized.push_back(large);
    expect(owner && fvm_movie_raster_effect(owner, FVM_BLEND_NORMAL, oversized,
        &group, 0, false) == FVM_OK &&
        fvm_movie_raster_path(group, path, red, 0, 0, false) == FVM_OK &&
        fvm_movie_raster_draw(owner, &surface) == FVM_OUT_OF_MEMORY,
        "oversized required plane fails, no viewport fallback");
    fvm_movie_raster_destroy(owner);
    fvm_path_destroy(path);
    fvm_raster_cache_release(cache);
}
#endif
}


/* EN: Exercise both paths when a renderer is compiled.
 * RU: Проверить оба пути при наличии рендерера. */
int main()
{
    layer();
    secondary_layer();
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    FVM_Context *context = 0;
    expect(fvm_config_init(&config) == FVM_OK && fvm_runtime_create(&config, &runtime) == FVM_OK &&
        fvm_context_create(runtime, &context) == FVM_OK, "create managed scene owner");
    scene_record(context);
    secondary_record(context);
#if !defined(NO_GRAPHICS)
    polled_recording(context);
    recording();
#endif
    fvm_context_destroy(context);
    fvm_runtime_destroy(runtime);
    std::puts("Detached ShaderFilter: primary/secondary, crop, scene record, budget, offscreen, cache and sample poll passed");
    return 0;
}
