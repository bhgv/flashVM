/* Copyright (c) 2027 bhgv
 * EN: Owned rigid-joint GLB skin for host tools and software or GPU renderers.
 * RU: Скелетная сетка GLB с жёсткими суставами для инструментов, CPU и GPU.
 */
#ifndef MODELIO_GLTF_SKIN_H
#define MODELIO_GLTF_SKIN_H
#include "gltf.h"

#ifdef __cplusplus
extern "C" {
#endif

#define MODELIO_SKIN_JOINTS 64u    /* Palette entries / Размер палитры. */
#define MODELIO_SKIN_NAME 128u     /* UTF-8 bytes with NUL / Байты UTF-8 с нулём. */
#define MODELIO_SKIN_LINKS 4u      /* JOINTS_0 lanes / Компоненты JOINTS_0. */
#define MODELIO_SKIN_EPSILON 1e-4  /* Weight, quaternion and bind tolerance / Допуск весов, вращений и матриц. */


typedef struct modelio_gltf_joint {
    char name[MODELIO_SKIN_NAME]; /* Unique label / Уникальное имя. */
    int parent;                    /* Earlier joint or -1 / Предыдущая кость либо -1. */
    float translation[3];          /* Local offset / Локальный перенос. */
    float rotation[4];             /* Local quaternion XYZW / Локальный кватернион. */
} modelio_gltf_joint;


typedef struct modelio_gltf_influence {
    unsigned char joint[MODELIO_SKIN_LINKS]; /* Palette indices / Индексы костей. */
    float weight[MODELIO_SKIN_LINKS];        /* Source factors / Исходные веса. */
} modelio_gltf_influence;


typedef struct modelio_gltf_skin {
    modelio_gltf_mesh *mesh;                /* Owned bind mesh / Исходная сетка. */
    modelio_gltf_influence *links;          /* One row per vertex / Строка на вершину. */
    modelio_gltf_image_view image;          /* Borrowed base color or empty / Срез цвета либо пусто. */
    size_t joint_count;                     /* Active prefix / Заполненная часть. */
    modelio_gltf_joint joints[MODELIO_SKIN_JOINTS]; /* Parent first / Сначала родитель. */
} modelio_gltf_skin;


/* EN: Read one trusted GLB of size bytes from data, limiting parser and result
 * allocations to max_bytes. Set *out only on success. No I/O. Only image.data borrows the input.
 * RU: Прочитать доверенный GLB data из size байт с бюджетом max_bytes для
 * разбора и результата. Менять *out только при успехе. Без I/O. Только image.data зависит от входа. */
modelio_glb_status modelio_gltf_decode_skin(const void *data, size_t size,
    size_t max_bytes, modelio_gltf_skin **out);


/* EN: Release skin and its owned arrays once, or accept NULL.
 * RU: Освободить skin со всеми массивами один раз. Допустим NULL. */
void modelio_gltf_skin_free(modelio_gltf_skin *skin);

#ifdef __cplusplus
}
#endif
#endif
