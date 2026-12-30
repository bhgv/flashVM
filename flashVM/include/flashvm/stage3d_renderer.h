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

#ifdef __cplusplus
}
#endif
#endif
