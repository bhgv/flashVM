/* Copyright (c) 2026 bhgv
 * EN: Decode common SWF rectangles in the supported path coordinate domain.
 * RU: Декодирование прямоугольников SWF в диапазоне координат контуров.
 */
#ifndef FVM_SWF_GEOMETRY_HPP
#define FVM_SWF_GEOMETRY_HPP /* Guard the RECT reader. */
#include "reader.hpp"
#include "flashvm/swf.h"

#define FVM_SWF_RECT_FIELD_BITS 5U                /* Width of a RECT's coordinate-width field. */
#define FVM_SWF_SHAPE_TWIP_LIMIT 20000000L        /* Shared coordinate limit for decoded path geometry. */


/* EN: Test whether a twip coordinate fits the decoded path domain.
 * RU: Проверить, помещается ли координата в диапазон контуров. */
inline bool fvm_swf_shape_coordinate(long twips)
{
    return twips >= -FVM_SWF_SHAPE_TWIP_LIMIT && twips <= FVM_SWF_SHAPE_TWIP_LIMIT;
}


/* EN: Consume one RECT from reader, returning its ordered pixel bounds.
 * RU: Прочитать RECT из reader и вернуть упорядоченные границы в пикселях. */
inline bool fvm_swf_read_rect(FVM_SWFReader &reader, FVM_PathBounds &out)
{
    unsigned int width = (unsigned int)reader.bits(FVM_SWF_RECT_FIELD_BITS);
    long left = reader.signed_bits(width);
    long right = reader.signed_bits(width);
    long top = reader.signed_bits(width);
    long bottom = reader.signed_bits(width);
    reader.align();
    if (!reader.good() || left > right || top > bottom || !fvm_swf_shape_coordinate(left) ||
        !fvm_swf_shape_coordinate(right) || !fvm_swf_shape_coordinate(top) || !fvm_swf_shape_coordinate(bottom))
    {
        return false;
    }
    out.x_min = (left) / (double)FVM_SWF_TWIPS_PER_PIXEL;
    out.x_max = (right) / (double)FVM_SWF_TWIPS_PER_PIXEL;
    out.y_min = (top) / (double)FVM_SWF_TWIPS_PER_PIXEL;
    out.y_max = (bottom) / (double)FVM_SWF_TWIPS_PER_PIXEL;
    return true;
}
#endif
