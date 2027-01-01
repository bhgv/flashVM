/* Copyright (c) 2027 bhgv
 * [GC:] EN: Shared, prevalidated pixel conversion for AVM2 and FRE.
 * RU: Общие преобразования проверенных пикселей AVM2 и FRE.
 */
#ifndef FVM_AVM2_BITMAP_ARGB_HPP
#define FVM_AVM2_BITMAP_ARGB_HPP
#include "../standard/bitmap_region.hpp"

namespace fvm_avm2
{


/* [GC:] EN: Round the edges of a fresh region.box to even and clip to
 * the live bitmap. Empty intersections leave the initial zero extent.
 * RU: Округлить края нового region.box к чётному и отсечь по живому
 * растру. При пустом пересечении сохранить исходный нулевой размер. */
void bitmap_pixel_bounds(FVM_BitmapRegion &region, const FVM_BitmapState &pixels);


/* [GC:] EN: Write all clipped pixels as ARGB words in the selected order.
 * Borrow rooted bitmap and independent destination of four bytes per pixel.
 * RU: Записать видимую область словами ARGB в выбранном порядке байтов.
 * Заимствовать закреплённый растр и отдельный выход по четыре байта на точку. */
void bitmap_export_argb(const FVM_BitmapState &bitmap, const FVM_BitmapRegion &region,
    unsigned char *destination, bool little);


/* [GC:] EN: Import count complete words, at most the clipped area. Input
 * and rooted bitmap do not alias. No callback, allocation or publication.
 * RU: Взять count полных слов в пределах отсечённой области. Источник
 * отделён от закреплённого растра. Без вызовов, выделения и публикации. */
void bitmap_import_argb(FVM_BitmapState &bitmap, const FVM_BitmapRegion &region,
    const unsigned char *source, size_t count, bool little);
}
#endif
