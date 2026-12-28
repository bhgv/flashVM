/* Copyright (c) 2026 bhgv
 * EN: Decode immutable CPU ATF assets independently of the graphics owner.
 * RU: Декодировать неизменяемые CPU-изображения ATF отдельно от владельца GPU.
 */
#include "graphics_atf_image_private.h"
#include <stdlib.h>


/* EN/RU: Contract/Договор — graphics_atf_private.h. */
FVM_Result fvm_atf_decode_span(const FvmAtfPlan *plan, unsigned int face,
    unsigned int level, unsigned char *rgba)
{
    const FvmAtfLevel *span = &plan->spans[face][level];
    if (plan->codec == ATF_CODEC_ETC)
    {
        return fvm_atf_decode_etc1(span, plan->info.format, rgba);
    }
    if (plan->codec == ATF_CODEC_ETC2)
    {
        return fvm_atf_decode_etc2(span, plan->info.format, rgba);
    }
    if (plan->codec == ATF_CODEC_PVRTC)
    {
        fvm_atf_decode_pvrtc(span, plan->info.format, rgba);
    }
    else
    {
        fvm_atf_decode_level(span, plan->info.format, rgba);
    }
    return FVM_OK;
}


/* EN: Fill exact face-major packed output. plan: validated borrowed plan;
 * rgba: writable info.rgba_bytes. May partially write only private staging;
 * returns first decoder failure, no provider/VM access or allocation.
 * RU: Заполнить точный плотный выход по граням. plan — проверенный план;
 * rgba — доступные info.rgba_bytes. Частичное изменение только приватного
 * буфера; первый отказ декодера, без провайдера/VM/выделений. */
static FVM_Result decode(const FvmAtfPlan *plan, unsigned char *rgba)
{
    unsigned int face;
    for (face = 0; face < plan->info.faces; ++face)
    {
        unsigned int level;
        for (level = 0; level < plan->info.levels; ++level)
        {
            const FvmAtfLevel *span = &plan->spans[face][level];
            FVM_Result result = fvm_atf_decode_span(plan, face, level, rgba);
            if (result != FVM_OK)
            {
                return result;
            }
            rgba += (size_t)span->width * span->height * ATF_RGBA_BYTES;
        }
    }
    return FVM_OK;
}


/* EN/RU: Contract/Договор — graphics_atf.h. */
FVM_API FVM_Result fvm_graphics_atf_image_decode(const void *data, size_t available_bytes,
    size_t max_rgba_bytes, FVM_GraphicsAtfImage **out)
{
    FvmAtfPlan plan;
    FVM_GraphicsAtfImage *image;
    FVM_Result result;
    if (!out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    result = fvm_atf_plan(data, available_bytes, &plan);
    if (result != FVM_OK)
    {
        return result;
    }
    if (plan.info.rgba_bytes > max_rgba_bytes ||
        plan.info.rgba_bytes > (size_t)-1 - sizeof(*image))
    {
        return FVM_OUT_OF_MEMORY;
    }
    image = (FVM_GraphicsAtfImage *)malloc(sizeof(*image) + plan.info.rgba_bytes);
    if (!image)
    {
        return FVM_OUT_OF_MEMORY;
    }
    image->info = plan.info;
    result = decode(&plan, (unsigned char *)(image + 1));
    if (result != FVM_OK)
    {
        free(image);
        return result;
    }
    *out = image;
    return FVM_OK;
}


/* EN/RU: Contract/Договор — graphics_atf.h. */
FVM_API FVM_Result fvm_graphics_atf_image_info(const FVM_GraphicsAtfImage *image,
    FVM_GraphicsAtfInfo *out)
{
    if (!image || !out || out->struct_size != sizeof(*out))
    {
        return FVM_INVALID_ARGUMENT;
    }
    *out = image->info;
    return FVM_OK;
}


/* EN/RU: Contract/Договор — graphics_atf.h. */
FVM_API void fvm_graphics_atf_image_destroy(FVM_GraphicsAtfImage *image)
{
    free(image);
}
