/* Copyright (c) 2026 bhgv
 * EN: Map retained FlashVM textures to Clutter actors on the GUI owner thread.
 * RU: Сопоставление текстур FlashVM с актёрами Clutter в потоке интерфейса.
 */
#ifndef FVM_CLUTTER_LAYER_VIEW_H
#define FVM_CLUTTER_LAYER_VIEW_H
#include "flashvm/host_layers.h"
#include <clutter/clutter.h>


/* EN: Own the cache and borrow actor storage from the still-live stage.
 * RU: Владеть кэшем и заимствовать актёров у работающей сцены. */
typedef struct LayerView
{
    FVM_HostLayers *cache;                     /* Retains local pixels for the current scene. */
    ClutterActor *stage;                       /* Stage that owns all the actors below. */
    ClutterActor *actors[FVM_HOST_LAYER_LIMIT]; /* One texture actor per painter slot. */
    unsigned long revisions[FVM_HOST_LAYER_LIMIT]; /* Last revision uploaded per slot. */
    ClutterActor *flat;                        /* One full-frame actor for the ordinary raster path. */
    unsigned char *pixels;                     /* Owned full-frame buffer allocated on demand. */
    unsigned width;                            /* Software surface width. */
    unsigned height;                           /* Software surface height. */
    unsigned uploads;                          /* Total texture updates for the demo smoke test. */
} LayerView;


/* EN: Allocate the cache for a live stage and nonzero dimensions.
 * RU: Создать кэш для живой сцены с ненулевыми размерами. */
FVM_Result layer_view_init(LayerView *view, ClutterActor *stage, unsigned width, unsigned height);


/* EN: Free CPU state, leaving actor ownership to the stage.
 * RU: Освободить ресурсы CPU. Актёрами владеет сцена. */
void layer_view_release(LayerView *view);


/* [GC:] EN: Present a borrowed root, updating only changed textures. Fall back
 * to one software image on FVM_UNSUPPORTED. Call on the VM and Clutter owner.
 * RU: Показать заимствованный корень, обновляя лишь изменённые текстуры. При
 * FVM_UNSUPPORTED использовать один программный кадр. Вызывать у владельца VM и Clutter. */
FVM_Result layer_view_present(LayerView *view, FVM_Context *context, FVM_Object *root);
#endif
