/* Copyright (c) 2026 bhgv
 * EN: Copied metadata for one pending desktop pane repaint.
 * RU: Скопированные метаданные отложенной перерисовки панели.
 */
#ifndef FLASHVM_PLAYER_VIEW_DAMAGE_H
#define FLASHVM_PLAYER_VIEW_DAMAGE_H
#include "../render/movie_raster.h"

#define PAIRED_DAMAGE_LIMIT 32U /* Maximum queued pane invalidations per movie owner. */
typedef struct PairedDamage
{
    FVM_DesktopDamage bounds; /* Cached stack position and screen bounds. */
    unsigned long serial;     /* Last invalidation published by the script owner. */
    unsigned long painted;    /* Invalidation whose clipped pixels are current. */
    int covered[4];           /* Repainted rectangle relative to the pane tile. */
    unsigned key;             /* Stable pane identity when the stack order changes. */
    unsigned slot;            /* Rooted clip property on this owner's HostInput. */
} PairedDamage;
#endif
