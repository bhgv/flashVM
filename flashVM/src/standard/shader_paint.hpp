/* Copyright (c) 2026 bhgv
 * [GC:] EN: Retained sampled Shader paint, sharing the existing bitmap paint slot.
 * RU: Удерживаемый стиль Shader с выборкой в существующем слоте bitmap.
 */
#ifndef FVM_SHADER_PAINT_HPP
#define FVM_SHADER_PAINT_HPP
#include "bitmap_fill.hpp"


/* EN: Inspect the private paint discriminator, never a guest property.
 * RU: Проверить закрытый признак стиля, не свойство скрипта. */
bool fvm_shader_paint_record(const FVM_Object *record);


/* [GC:] EN: Publish a captured shader and matrix to the borrowed drawing state.
 * RU: Опубликовать снимок Shader и матрицы в заимствованном состоянии пера. */
FVM_Result fvm_movieclip_shader_style(FVM_Context *context, FVM_Object *data,
    const FVM_Value &shader, const FVM_Affine &matrix, bool stroke);


/* [GC:] EN: Evaluate a retained shader in destination-space affine coordinates.
 * The detached raster recorder copies the resulting RGBA tile, not VM handles.
 * Optional projection maps device pixel centers into the clip-local plane.
 * RU: Вычислить удержанный Shader в аффинных координатах назначения.
 * Независимая запись растра копирует RGBA-тайл, не указатели VM.
 * Необязательная проекция переводит центры пикселей в плоскость клипа. */
FVM_Result fvm_movieclip_shader_draw(FVM_Context *context, FVM_Object &record,
    const FVM_Affine &world, const FVM_Path *path, FVM_RasterSurface *destination,
    const double *multiply, const double *add, int even_odd, double stroke_width,
    FVM_StrokeCaps cap, unsigned join, FVM_MovieRaster *recording, double miter_limit,
    const FVM_ProjectivePaintMap *projection);

#endif
