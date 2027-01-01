/* Copyright (c) 2027 bhgv
 * EN: Shared AS3 and FRE channel remapping.
 * RU: Общая замена каналов для AS3 и FRE.
 */
#ifndef FVM_AVM2_BITMAP_PALETTE_HPP
#define FVM_AVM2_BITMAP_PALETTE_HPP
#include "bitmap_color_constants.h"
#include "../standard/bitmap_region.hpp"
#include <stdint.h>
class FVM_ExecutionWorkScope;

namespace fvm_avm2
{


/* EN: One ARGB contribution for each possible byte of R, G, B and A.
 * RU: Вклад в ARGB для каждого значения байта R, G, B и A. */
typedef uint32_t BitmapColorTable[FVM_AVM2_BITMAP_CHANNEL_MAX + 1U];
typedef BitmapColorTable BitmapPalette[FVM_AVM2_BITMAP_CHANNELS];


/* EN: Fill one omitted channel with its identity contribution.
 * RU: Сохранить исходные биты одного пропущенного канала. */
void bitmap_identity_table(unsigned channel, uint32_t *table);


/* [GC:] EN: Borrow rooted bitmaps and their clipped region. Charge and
 * snapshot before writing. A zero limit denotes an unlimited VM.
 * RU: Заимствовать удерживаемые растры и отсечённую область. Учесть работу
 * и снять копию до записи. Нулевой лимит обозначает VM без ограничения. */
FVM_Result bitmap_remap(FVM_ExecutionWorkScope &work, FVM_Object &target, FVM_BitmapState &destination,
    const FVM_BitmapState &source, const FVM_BitmapRegion &region, const BitmapPalette &tables, size_t limit);
}
#endif
