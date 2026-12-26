/* Copyright (c) 2026 bhgv
 * EN: Convert a completed finite PBJ grid using shared C and bitmap helpers.
 * RU: Преобразовать завершённую сетку PBJ общими C-функциями и растром.
 */
#include "shader_job_bitmap.hpp"
#include "activation.hpp"
#include "bitmap.hpp"
#include "flashvm/pbj_rgba.h"

namespace fvm_avm2
{


/* EN/RU: See shader_job_bitmap.hpp. / См. shader_job_bitmap.hpp. */
FVM_Result publish_shader_bitmap(FVM_Object &target, FVM_BitmapState &bitmap,
    FVM_ExecutionWorkScope &work, const fvm_detail::vector<float> &output,
    unsigned int channels)
{
    const size_t size = bitmap.pixels.size();
    const size_t limit = byte_array_limit(target.owner);
    if (output.size() > limit / sizeof(float) ||
        size > limit - output.size() * sizeof(float))
    {
        return FVM_OUT_OF_MEMORY;
    }
    FVM_Result status = charge_byte_array(work, size);
    if (status != FVM_OK)
    {
        return status;
    }
    Bytes staged;
    status = resize_amf_bytes(work, staged, size, limit - output.size() * sizeof(float));
    if (status != FVM_OK)
    {
        return status;
    }
    status = fvm_pbj_float_rgba8(output.begin(), output.size(), size / 4,
        channels, bitmap.transparent, staged.begin(), staged.size());
    if (status != FVM_OK)
    {
        return status;
    }
    for (size_t i = 0; i < size; i += 4)
    {
        status = work.step();
        if (status != FVM_OK)
        {
            return status;
        }
        bitmap_flash_rgb(staged.begin() + i);
    }
    bitmap.pixels.swap(staged);
    return fvm_bitmap_publish_write(target);
}
}
