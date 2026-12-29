/* Copyright (c) 2026 bhgv
 * EN: Keep AIR header numbers sparse and opt-in.
 * RU: Явный выбор разреженных номеров заголовков AIR.
 */
#ifndef FVM_AIR_PROFILE_HPP
#define FVM_AIR_PROFILE_HPP /* Internal guard / Защита заголовка. */
#include "flashvm/air.h"
#include "format_constants.h"

namespace fvm_air
{
const unsigned int Air33Header = 44; /* AIR 33.1. */
const unsigned int Air50Header = 50; /* AIR 50.x. */
const unsigned int Air51Header = 51; /* AIR 51.x. */


/* EN: Zero denotes an unknown selector. RU: Ноль для неизвестного селектора. */
inline unsigned int header(FVM_AIRProfile profile)
{
    switch (profile)
    {
    case FVM_AIR_33_1:
        return Air33Header;
    case FVM_AIR_50:
        return Air50Header;
    case FVM_AIR_51:
        return Air51Header;
    default:
        return 0;
    }
}


/* EN: Metadata from an already admitted root. Never use to authorize an input.
 * RU: Метаданные уже допущенного корня. Не использовать для допуска входа. */
inline bool retained(unsigned int version)
{
    return version == Air33Header || version == Air50Header || version == Air51Header;
}
}
#endif
