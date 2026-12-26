/* Copyright (c) 2026 bhgv
 * EN: Validate logical Unicode scalars and compute visual ordering with FriBidi.
 * RU: Проверить логические скаляры Unicode и получить визуальный порядок через FriBidi.
 */
#include "flashvm/font.h"
#include "font_shape_constants.h"
#include "font_direction.hpp"
#include "../details/vector.hpp"
#include <cstring>
#include <climits>


/* EN: Validate logical scalar count, direction enum and required output arrays before writes.
 * RU: Проверить logical/count, enum direction и обязательные массивы до записи. */
static bool valid_bidi_input(const unsigned int *logical,
                             size_t count,
                             const FVM_TextDirection *direction,
                             const unsigned int *visual,
                             const size_t *map,
                             const unsigned char *levels)
{
    if (!direction || !valid_shape_direction(*direction) || (!logical && count) || (!visual && count) ||
        (!map && count) || (!levels && count) || count > FVM_FONT_BIDI_MAX_SCALARS)
    {
        return false;
    }
    for (size_t i = 0; i < count; ++i)
    {
        if (logical[i] > FVM_FONT_UNICODE_MAX ||
            (logical[i] >= FVM_FONT_SURROGATE_BEGIN && logical[i] <= FVM_FONT_SURROGATE_END))
        {
            return false;
        }
    }
    return true;
}

#ifdef FVM_HAS_FONTS
#include "fribidi.h"


/* EN: Resolve base direction and reorder borrowed logical scalars to visual/map/levels.
 * RU: Определить direction и переставить logical/count в массивы visual/map/levels. */
extern "C" FVM_Result fvm_text_bidi(const unsigned int *logical,
                                    size_t count,
                                    FVM_TextDirection *direction,
                                    unsigned int *visual,
                                    size_t *map,
                                    unsigned char *levels)
{
    if (!valid_bidi_input(logical, count, direction, visual, map, levels))
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (!count)
    {
        if (*direction == FVM_TEXT_AUTO)
        {
            *direction = FVM_TEXT_LTR;
        }
        return FVM_OK;
    }
    try
    {
        fvm_detail::vector<FriBidiChar> chars(count);
        fvm_detail::vector<FriBidiCharType> types(count);
        fvm_detail::vector<FriBidiBracketType> brackets(count);
        fvm_detail::vector<FriBidiLevel> embedding(count);
        fvm_detail::vector<FriBidiStrIndex> indices(count);
        for (size_t i = 0; i < count; ++i)
        {
            chars[i] = logical[i];
            indices[i] = (FriBidiStrIndex)i;
        }
        fribidi_get_bidi_types(chars.begin(), (FriBidiStrIndex)count, types.begin());
        fribidi_get_bracket_types(chars.begin(), (FriBidiStrIndex)count, types.begin(), brackets.begin());
        FriBidiParType base = *direction == FVM_TEXT_AUTO  ? FRIBIDI_PAR_ON
                              : *direction == FVM_TEXT_LTR ? FRIBIDI_PAR_LTR
                                                           : FRIBIDI_PAR_RTL;
        if (!fribidi_get_par_embedding_levels_ex(
                types.begin(), brackets.begin(), (FriBidiStrIndex)count, &base, embedding.begin()))
        {
            return FVM_OUT_OF_MEMORY;
        }
        /* EN: Retain logical levels before reorder_line changes trailing space levels.
         * RU: Сохранить логические уровни до изменения уровней конечных пробелов. */
        fvm_detail::vector<FriBidiLevel> saved = embedding;
        if (!fribidi_reorder_line(FRIBIDI_FLAG_REORDER_NSM,
                                  types.begin(),
                                  (FriBidiStrIndex)count,
                                  0,
                                  base,
                                  embedding.begin(),
                                  chars.begin(),
                                  indices.begin()))
        {
            return FVM_OUT_OF_MEMORY;
        }
        for (size_t i = 0; i < count; ++i)
        {
            visual[i] = chars[i];
            map[i] = (size_t)indices[i];
            levels[i] = (unsigned char)saved[i];
        }
        *direction = FRIBIDI_IS_RTL(base) ? FVM_TEXT_RTL : FVM_TEXT_LTR;
        return FVM_OK;
    }
    catch (...)
    {
        return FVM_OUT_OF_MEMORY;
    }
}
#else
/* EN: Resolve base direction and reorder borrowed logical scalars to visual/map/levels.
 * RU: Определить direction и переставить logical/count в массивы visual/map/levels. */
extern "C" FVM_Result fvm_text_bidi(const unsigned int *logical,
                                    size_t count,
                                    FVM_TextDirection *direction,
                                    unsigned int *visual,
                                    size_t *map,
                                    unsigned char *levels)
{
    return valid_bidi_input(logical, count, direction, visual, map, levels) ? FVM_UNSUPPORTED : FVM_INVALID_ARGUMENT;
}
#endif
