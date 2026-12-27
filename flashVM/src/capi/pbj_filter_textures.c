/* Copyright (c) 2026 bhgv
 * EN: Admit and sample detached additional filter textures through the C ABI.
 * RU: Допуск и выборка независимых дополнительных текстур фильтра через C ABI.
 */
#include "flashvm/pbj_filter_textures.h"
#include "pbj_texture_private.h"


/* EN/RU: See pbj_filter_textures.h. / См. pbj_filter_textures.h. */
FVM_Result fvm_pbj_filter_texture_set_init(const FVM_PbjFloatPlan *plan,
    unsigned int primary, const FVM_PbjFilterTextureBinding *bindings, size_t count,
    FVM_PbjFilterTextureSet *out)
{
    FVM_PbjFilterTextureSet staged;
    size_t i;
    unsigned int index;
    unsigned int channels;

    if (!plan || !out || (count && !bindings) ||
        count >= FVM_PBJ_TEXTURE_INDICES || primary >= FVM_PBJ_TEXTURE_INDICES) {
        return FVM_INVALID_ARGUMENT;
    }
    if (fvm_pbj_float_texture_channels(plan, primary) != 4) {
        return FVM_UNSUPPORTED;
    }
    for (index = 0; index < FVM_PBJ_TEXTURE_INDICES; ++index) {
        staged.views[index] = NULL;
    }
    for (i = 0; i < count; ++i) {
        index = bindings[i].index;
        if (index >= FVM_PBJ_TEXTURE_INDICES || index == primary || staged.views[index]) {
            return FVM_INVALID_ARGUMENT;
        }
        channels = fvm_pbj_float_texture_channels(plan, index);
        if (!channels || !pbj_texture_shape(&bindings[i].view, channels)) {
            return FVM_INVALID_ARGUMENT;
        }
        staged.views[index] = &bindings[i].view;
    }
    for (index = 0; index < FVM_PBJ_TEXTURE_INDICES; ++index) {
        if (index != primary && fvm_pbj_float_texture_channels(plan, index) && !staged.views[index]) {
            return FVM_INVALID_ARGUMENT;
        }
    }
    *out = staged;
    return FVM_OK;
}


/* EN/RU: See pbj_filter_textures.h. / См. pbj_filter_textures.h. */
FVM_Result fvm_pbj_filter_texture_set_sample(void *opaque, unsigned int index,
    FVM_PbjTextureFilter filter, float x, float y, float *result, size_t count)
{
    const FVM_PbjFilterTextureSet *set;

    set = (const FVM_PbjFilterTextureSet *)opaque;
    if (!set || index >= FVM_PBJ_TEXTURE_INDICES) {
        return FVM_INVALID_ARGUMENT;
    }
    if (!set->views[index]) {
        return FVM_NOT_FOUND;
    }
    return fvm_pbj_texture_sample(set->views[index], x, y, filter, FVM_PBJ_TEXTURE_ZERO, result, count);
}
