/* Copyright (c) 2027 bhgv
 * EN: Owned rigid-joint animation extracted independently of GLB geometry.
 * RU: Движение жёстких суставов независимо от геометрии GLB.
 */
#ifndef MODELIO_GLTF_MOTION_H
#define MODELIO_GLTF_MOTION_H
#include "gltf_skin.h"

#ifdef __cplusplus
extern "C" {
#endif

#define MODELIO_MOTION_KEYS 256u /* Shared key times / Общие моменты ключей. */
#define MODELIO_STEP_TRANSLATION 1u /* Hold XYZ / Удерживать XYZ. */
#define MODELIO_STEP_ROTATION 2u    /* Hold XYZW / Удерживать XYZW. */


typedef struct modelio_gltf_pose {
    float translation[3]; /* Local XYZ / Локальный перенос. */
    float rotation[4];    /* Local XYZW quaternion / Локальный кватернион. */
} modelio_gltf_pose;


typedef struct modelio_gltf_motion {
    size_t clip_count;  /* Source animation count / Число клипов в файле. */
    size_t joint_count; /* Active joints / Число суставов. */
    size_t key_count;   /* Active timestamps / Число ключей. */
    modelio_gltf_joint joints[MODELIO_SKIN_JOINTS]; /* Bind transforms / Исходные позы. */
    float seconds[MODELIO_MOTION_KEYS]; /* Strictly increasing / Строго возрастают. */
    modelio_gltf_pose *poses; /* [key * joint_count + joint] / Ключи по порядку суставов. */
    unsigned char step[MODELIO_SKIN_JOINTS]; /* Per-joint path bits / Маска STEP по суставам. */
} modelio_gltf_motion;


/* EN: Read animation index from a trusted single-skin GLB data of size bytes.
 * Restrict live parser and result allocations to max_bytes. No I/O. Only
 * success sets *out. The entire result is independent of the source bytes.
 * RU: Прочитать анимацию index из доверенного GLB data размером size байт.
 * Ограничить память разбора и результата max_bytes. Без I/O. Менять *out
 * только при успехе. Результат полностью независим от исходного буфера. */
modelio_glb_status modelio_gltf_decode_motion(const void *data, size_t size,
    size_t index, size_t max_bytes, modelio_gltf_motion **out);


/* EN: Release motion and all its samples. NULL is accepted.
 * RU: Освободить motion со всеми позами. Допустим NULL. */
void modelio_gltf_motion_free(modelio_gltf_motion *motion);

#ifdef __cplusplus
}
#endif
#endif
