/* Copyright (c) 2026 bhgv
 * EN: Native per-context StageVideo and Stage3D host configuration.
 * RU: Нативная конфигурация StageVideo и Stage3D для контекста.
 */
#ifndef FVM_STAGE_PLANES_HPP
#define FVM_STAGE_PLANES_HPP
#include "stage_video.hpp"
#include "flashvm/stage3d_renderer.h"


/* EN: Scalar owner-thread Stage3D policy, independent of managed plane roots.
 * RU: Скалярная политика Stage3D потока владельца, отдельно от GC-корней. */
struct FVM_Stage3DHostState
{
    unsigned int count; /* EN: Admitted plane slots / RU: Допущенные слоты. */
    unsigned int next;  /* EN: Round-robin render request cursor / RU: Курсор очереди. */
    unsigned long standard_bytes; /* CPU Standard budget / Бюджет Standard на CPU. */
    unsigned long extended_bytes; /* Explicit reference budget / Явный бюджет. */
    double density;     /* Host pixels per logical unit / Плотность пикселей. */
    double zoom;        /* Independent browser zoom / Масштаб браузера. */
    int renderer;       /* Future auto requests / Будущие запросы auto. */
    FVM_GraphicsDevice *mesh; /* One offscreen bitmap renderer, no VM roots / Внеэкранное устройство без корней. */
    int alpha;          /* EN: 0 opaque, 1 source-over / RU: Режим альфы. */


    /* EN: One lazy automatic plane and historical opaque presentation.
     * RU: Один ленивый автоматический слой и непрозрачный исторический вывод. */
    FVM_Stage3DHostState() : count(FVM_STAGE3D_DEFAULT_PLANES), next(0), standard_bytes(0), extended_bytes(0),
        density(1), zoom(1), renderer(FVM_STAGE3D_AUTO), mesh(0), alpha(0)
    {
    }


    /* EN: Retire the optional mesh device on the VM owner after the last script.
     * RU: Удалить устройство сеток у владельца ВМ после последнего сценария. */
    ~FVM_Stage3DHostState()
    {
        fvm_graphics_device_destroy(mesh);
    }

  private:
    FVM_Stage3DHostState(const FVM_Stage3DHostState &); /* Unique owner / Единственный владелец. */
    FVM_Stage3DHostState &operator=(const FVM_Stage3DHostState &); /* No shared handles / Без копирования. */
};
#endif
