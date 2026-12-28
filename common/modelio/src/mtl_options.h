/* Copyright (c) 2026 bhgv
 * EN: Shared option grammar and validation masks for the MTL codec.
 * RU: Общая грамматика опций и маски проверки кодека MTL.
 */
#ifndef MODELIO_MTL_OPTIONS_H
#define MODELIO_MTL_OPTIONS_H
#include "modelio/mtl.h"

#define MTL_OPTION_SWITCHES (MODELIO_MTL_OPT_CLAMP | MODELIO_MTL_OPT_BLENDU | MODELIO_MTL_OPT_BLENDV | MODELIO_MTL_OPT_CC) /* Boolean options / Переключатели. */
#define MTL_OPTION_KNOWN (MTL_OPTION_SWITCHES | MODELIO_MTL_OPT_OFFSET | MODELIO_MTL_OPT_SCALE | MODELIO_MTL_OPT_TURBULENCE | MODELIO_MTL_OPT_MM | MODELIO_MTL_OPT_BUMP | MODELIO_MTL_OPT_CHANNEL | MODELIO_MTL_OPT_RESOLUTION) /* Supported flags / Поддержанные флаги. */

/* EN: Consume leading options from borrowed trimmed text data and size, for
 * map kind; leave the nonempty path in that range and fill zeroed opts on OK.
 * RU: Прочитать префикс опций из диапазона data/size для вида карты;
 * при OK оставить непустой путь и заполнить предварительно нулевые opts.
 */
modelio_mtl_status modelio_mtl_parse_options(const unsigned char **data,
    size_t *size, unsigned kind, modelio_mtl_map_options *opts);

#endif
