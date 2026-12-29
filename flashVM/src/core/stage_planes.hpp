/* Copyright (c) 2026 bhgv
 * EN: Native per-context StageVideo and Stage3D host configuration.
 * RU: Нативная конфигурация StageVideo и Stage3D для контекста.
 */
#ifndef FVM_STAGE_PLANES_HPP
#define FVM_STAGE_PLANES_HPP
#include "stage_video.hpp"
#include "flashvm/stage3d.h"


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
    int alpha;          /* EN: 0 opaque, 1 source-over / RU: Режим альфы. */


    /* EN: One lazy software plane and historical opaque presentation.
     * RU: Один ленивый программный слой и непрозрачный исторический вывод. */
    FVM_Stage3DHostState() : count(FVM_STAGE3D_DEFAULT_PLANES), next(0), standard_bytes(0), extended_bytes(0),
        density(1), zoom(1), alpha(0)
    {
    }
};
#endif
