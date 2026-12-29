/* Copyright (c) 2026 bhgv
 * EN: Format-specific reference color stores. Included by graphics_draw_raster.c.
 * RU: Запись цвета по формату. Подключается graphics_draw_raster.c.
 */
#include "graphics_half_private.h"


/* EN: Store to the selected attachment, preserving the common write mask.
 * Half attachments have preflighted replace-only state. Byte storage keeps
 * the original normalized blending path.
 * RU: Записать выбранную цель с общей маской. Half проверен на replace,
 * байтовый формат сохраняет прежний путь нормированного смешивания. */
static FVM_Result write_target_color(const FvmDrawTarget *target,const float *source,
    unsigned char *pixels,size_t index,unsigned int slot)
{
    if (target->half_color_mask & (1U<<slot))
    {
        return fvm_graphics_half_write(pixels+index*FVM_GRAPHICS_RGBA16F_BYTES,
            source,target->state.color_mask);
    }
    write_color(&target->state,source,pixels+index*FVM_REFERENCE_RGBA_BYTES);
    return FVM_OK;
}
