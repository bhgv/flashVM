/* Copyright (c) 2026 bhgv
 * EN: Retained pixel tile and the corresponding painter range.
 * RU: Сохранённая плитка пикселей и её диапазон команд.
 */
#ifndef FVM_MOVIE_RASTER_TILE_HPP
#define FVM_MOVIE_RASTER_TILE_HPP
#include "movie_raster_plane.hpp"


/* EN: Copied paint range and tile rectangle of a marked subtree.
 * RU: Копия диапазона команд и экранного прямоугольника поддерева. */
struct RasterMark
{
    int key;       /* Positive pane ID or a negative desktop range marker. */
    size_t first;  /* First paint of the subtree in recording order. */
    size_t end;    /* First paint after the subtree. */
    int x;         /* Integer horizontal origin in stage pixels. */
    int y;         /* Integer vertical origin in stage pixels. */
    unsigned w;    /* Tile width including a small antialias margin. */
    unsigned h;    /* Tile height including a small antialias margin. */
    double left;   /* Exact authored pane left after projection. */
    double top;    /* Exact authored pane top after projection. */
    double width;  /* Projected pane hit width. */
    double height; /* Projected pane hit height. */
    double header; /* Projected title-bar height. */
    double scale;  /* Projected horizontal scale for the control inset. */
    FVM_DesktopPaneStamp stamp; /* Visual identity, or zero for an uncertified subtree. */
};

/* EN: Cached tile for a marked pane. / RU: Кэш растра одной отмеченной панели. */
struct PaneTile
{
    RasterPlane plane; /* Complete transparent RGBA tile. */
    RasterPlane base;  /* Optional fixed paint below the transient top subtree. */
    RasterMark mark;   /* Paint range and current screen position. */
    bool bitmap_reused; /* Exact cached paint replaced rasterization in this tile. */
    bool hidden;       /* The owner accepted a local shelf drop. */
    unsigned long stroke; /* Nonzero revision of the incrementally painted stroke. */


    /* EN: Start a tile without an incremental stroke.
     * RU: Создать плитку без активного штриха. */
    PaneTile() : bitmap_reused(false), stroke(0)
    {
    }
};


#endif
