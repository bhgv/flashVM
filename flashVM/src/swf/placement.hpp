/* Copyright (c) 2026 bhgv
 * EN: Decode bounded display-list controls without holding managed objects.
 * RU: Декодирование ограниченных команд сцены без управляемых объектов.
 */
#ifndef FVM_SWF_PLACEMENT_HPP
#define FVM_SWF_PLACEMENT_HPP /* Guard the native placement model and reader. */
#include "clip_actions.hpp"
#include "../details/hash_table.hpp"


/* EN: Own the decoded optional fields and the eventual position in the timeline.
 * RU: Владеть необязательными полями и будущей позицией на шкале. */
struct FVM_SWFPlacement
{
    unsigned int frame;                         /* One-based frame containing this control. */
    unsigned int tag;                           /* Managed control tag after normalization. */
    unsigned int flags;                         /* Presence and move bits from the first placement byte. */
    unsigned int depth;                         /* Raw SWF depth before ActionScript conversion. */
    unsigned int character;                     /* Referenced dictionary ID when supplied. */
    unsigned long token;                        /* Stable creation identity within the timeline. */
    unsigned int clip_depth;                    /* Raw inclusive mask end; zero disables masking. */
    unsigned int ratio;                         /* Optional character morph ratio. */
    unsigned int tab_index;                     /* Tab order assigned by SetTabIndex. */
    unsigned long background;                   /* RGB24 value for SetBackgroundColor. */
    unsigned int effect_flags;                   /* Presence flags from the second PlaceObject3 byte. */
    unsigned int blend_mode;                     /* SWF blend selector if authored. */
    bool cache_bitmap;                           /* Whether the placement requests a raster layer. */
    fvm_detail::vector<unsigned char> filter_wire; /* Owned and validated FILTERLIST bytes. */
    FVM_Affine matrix;                          /* Optional pixel-space transform. */
    FVM_SWFColorTransform color;                /* Optional RGBA color transform. */
    fvm_detail::string name;                    /* Copied instance name if present. */
    fvm_detail::vector<FVM_SWFClipAction> events; /* Placement-specific AVM1 ranges in the canonical SWF. */


    /* EN: Start without optional fields and with an identity matrix.
     * RU: Начать без необязательных полей и с единичной матрицей. */
    FVM_SWFPlacement() : frame(0), tag(0), flags(0), depth(0), character(0), token(0), clip_depth(0), ratio(0),
        tab_index(0), background(0), effect_flags(0), blend_mode(0), cache_bitmap(false)
    {
        matrix.xx = matrix.yy = 1;
        matrix.xy = matrix.yx = matrix.x0 = matrix.y0 = 0;
    }
};


/* EN: Read size bytes at offset in the canonical source and check referenced
 * symbols in known. Tag and version select the format, avm2 admits depth zero.
 * Discard out on error.
 * RU: Прочитать size байтов по offset в каноническом source и найти ресурсы
 * в known. Тег и версия задают формат, avm2 допускает нулевую глубину.
 * При ошибке вызывающий отбрасывает out. */
FVM_Result fvm_swf_read_placement(const unsigned char *source, size_t offset, size_t size, unsigned tag, unsigned version,
    const fvm_detail::map<unsigned long, bool> &known, bool avm2, FVM_SWFPlacement &out);
#endif
