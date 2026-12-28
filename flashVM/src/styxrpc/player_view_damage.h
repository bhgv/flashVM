/* Copyright (c) 2026 bhgv
 * EN: Copied metadata for one pending desktop pane repaint.
 * RU: Скопированные метаданные отложенной перерисовки панели.
 */
#ifndef FLASHVM_PLAYER_VIEW_DAMAGE_H
#define FLASHVM_PLAYER_VIEW_DAMAGE_H
#include "../render/movie_raster.h"

#define PAIRED_DAMAGE_LIMIT 32U /* Maximum queued pane invalidations per movie owner. */
enum PairedPaneUpdate
{
    PAIRED_PANE_PREVIEW,
    PAIRED_PANE_EDITOR,
    PAIRED_PANE_TAB,
    PAIRED_PANE_VIEWPORT
};

#define PAIRED_INK_BATCH 32U /* Maximum native samples before using the vector recovery path. */


/* EN: Owner-private stroke coverage and unpublished segment batch.
 * RU: Покрытие мазка и неопубликованная порция отрезков у владельца. */
typedef struct PairedInk
{
    FVM_MovieInk *raster;                     /* Coverage and underpaint once rendering starts. */
    FVM_StrokeSegment segments[PAIRED_INK_BATCH]; /* Copied endpoints pending presentation. */
    unsigned long stroke;                     /* Presentation revision at the first sample. */
    unsigned long serial;                     /* Latest revision represented by the batch. */
    unsigned long rgb;                        /* Constant straight RGB for this stroke. */
    double radius;                            /* Constant radius in stage pixels. */
    unsigned key;                             /* Supported marked pane, zero when inactive. */
    unsigned count;                           /* Number of queued segments. */
    double area;                              /* Upper bound of pending capsule-box pixel work. */
} PairedInk;


/* EN: Current queued pane paint. / RU: Текущее обновление панели в очереди. */
typedef struct PairedDamage
{
    FVM_DesktopDamage bounds; /* Cached stack position and screen bounds. */
    unsigned long first;      /* Earliest revision of this entry and mode. */
    unsigned long serial;     /* Last invalidation published by the script owner. */
    unsigned long painted;    /* Invalidation whose clipped pixels are current. */
    int covered[4];           /* Repainted rectangle relative to the pane tile. */
    int dirty[4];             /* Accumulated damage in pane coordinates, if bounded. */
    unsigned key;             /* Stable pane identity when the stack order changes. */
    unsigned slot;            /* Rooted clip property on this owner's HostInput. */
    int progressive;          /* Accept intermediate revisions of a growing preview. */
    int bounded;              /* Only dirty[] may have changed in this pane. */
    enum PairedPaneUpdate editor_input; /* A certified local tab or viewport input. */
    int settled_editor;       /* The unchanged desktop base was certified for this editor patch. */
} PairedDamage;
#endif
