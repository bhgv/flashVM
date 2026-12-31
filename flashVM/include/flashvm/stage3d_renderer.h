/* Copyright (c) 2026 bhgv
 * EN: Stage3D renderer selection and copy-only device diagnostics.
 * RU: Выбор рендерера Stage3D и диагностика устройства без заимствований.
 */
#ifndef FLASHVM_STAGE3D_RENDERER_H
#define FLASHVM_STAGE3D_RENDERER_H
#include "stage3d.h"

#ifdef __cplusplus
extern "C"
{
#endif

#define FVM_STAGE3D_AUTO 0 /* Hardware when verified, CPU otherwise / Проверенный GPU либо CPU. */
#define FVM_STAGE3D_CPU 1 /* Deterministic reference, no probing / Эталон без опроса. */
#define FVM_STAGE3D_ALLOW_SOFTWARE_GL 2 /* Also admit software GLES / Допустить и программный GLES. */
#define FVM_STAGE3D_GLES3 3 /* Explicit EGL/GLES hardware / Явный аппаратный GLES. */
#define FVM_STAGE3D_LABEL_SIZE 160 /* NUL included, bytes / Байт вместе с нулём. */


/* EN: Snapshot of one context generation. Counters saturate at ULONG_MAX.
 * RU: Снимок поколения контекста. Счётчики насыщаются на ULONG_MAX. */
typedef struct FVM_Stage3DRendererInfo
{
    size_t struct_size;        /* Set to sizeof(record) / Задать размер записи. */
    int policy;                /* Effective request / Действующий запрос. */
    int gles;                  /* GLES provider active / Активен GLES. */
    int hardware;              /* Active non-software driver / Активен аппаратный драйвер. */
    unsigned long gles_draws;  /* Completed GLES batches / Пакеты GLES. */
    unsigned long cpu_draws;   /* Completed CPU batches / Пакеты CPU. */
    char renderer[FVM_STAGE3D_LABEL_SIZE]; /* Probed GL renderer or empty / Имя GL или пусто. */
    char status[FVM_STAGE3D_LABEL_SIZE];   /* Selection or last fallback / Выбор или последний откат. */
} FVM_Stage3DRendererInfo;


/* EN: Set policy for subsequent requests on the idle owner thread. A queued
 * request retains its selection. AS3 software always takes precedence.
 * RU: На свободном потоке владельца задать режим будущих запросов. Очередь
 * сохраняет выбор. Явный software в AS3 имеет приоритет. */
FVM_API FVM_Result fvm_stage3d_set_renderer(FVM_Context *context, int policy);


/* EN: On the idle owner thread copy plane index diagnostics into sized out.
 * No live context returns FVM_NOT_FOUND. Failure leaves out unchanged.
 * RU: На свободном потоке владельца копировать диагностику слоя index в out
 * с заданным размером. Без контекста FVM_NOT_FOUND. При отказе out неизменен. */
FVM_API FVM_Result fvm_stage3d_renderer_info(FVM_Context *context, unsigned int index,
    FVM_Stage3DRendererInfo *out);

/* EN: Probe one selectable policy without an SWF/context, on the calling thread.
 * RU: Проверить режим без SWF/контекста в вызывающем потоке. */
FVM_API FVM_Result fvm_stage3d_probe_renderer(int policy, FVM_Stage3DRendererInfo *out);

/* EN: Read the default policy for future requests. / RU: Режим будущих запросов. */
FVM_API FVM_Result fvm_stage3d_get_renderer(FVM_Context *context, int *policy);

/* EN: Switch one live admitted plane, preserving logical buffers and counters.
 * Explicit GLES3 fails if unavailable; AUTO and software-GL may fall back.
 * Standard permits CPU or explicit diagnostic ALLOW_SOFTWARE_GL; Extended
 * and hardware-only matches retain their previous guarantees.
 * RU: Переключить допущенный живой слой, сохраняя буферы и счётчики.
 * Явный GLES3 при отсутствии GPU даёт отказ; auto и software-GL допускают CPU.
 * Standard допускает CPU или явную диагностику ALLOW_SOFTWARE_GL;
 * гарантии Extended и hardware-only сохраняются. */
FVM_API FVM_Result fvm_stage3d_switch_renderer(FVM_Context *context, unsigned int index, int policy);


/* EN: Copy the offscreen BitmapData mesh diagnostics on the idle VM owner.
 * Return FVM_NOT_FOUND until first allocation, preserving out on any error.
 * RU: На свободном потоке владельца скопировать диагностику сетки BitmapData.
 * До первого выделения FVM_NOT_FOUND. При отказе out не меняется. */
FVM_API FVM_Result fvm_stage3d_mesh_renderer_info(FVM_Context *context, FVM_Stage3DRendererInfo *out);

#ifdef __cplusplus
}
#endif
#endif
