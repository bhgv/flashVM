/* Copyright (c) 2026 bhgv
 * EN: Validate and retain the root scene and frame label records in SWF 9.
 * RU: Проверять и сохранять записи сцен и меток кадров корня SWF 9.
 */
#ifndef FVM_SWF_SCENE_LABELS_HPP
#define FVM_SWF_SCENE_LABELS_HPP
#include "flashvm/flashvm.h"

#define FVM_SWF_SCENE_TABLE "swf_scene_names" /* Ordered private entries indexed from zero. */
#define FVM_SWF_LABEL_TABLE "swf_frame_labels" /* Ordered private entries indexed from zero. */
#define FVM_SWF_NAMED_FRAME_SLOT 0U /* One-based position in the whole timeline. */
#define FVM_SWF_FRAME_NAME_SLOT 1U /* Retained UTF-8 scene or frame name. */


/* EN: Validate one borrowed tag. Every offset is checked against the declared frame count.
 * RU: Проверить тег в заимствованном буфере и смещения относительно числа кадров. */
FVM_Result fvm_swf_check_scene_labels(const unsigned char *data, size_t size, unsigned int total);


/* [GC:] EN: Copy a checked tag into the private frames table under the import barrier.
 * Charge temporary records to remaining if supplied.
 * RU: Скопировать проверенный тег в таблицу кадров под барьером импорта.
 * Если передан remaining, учесть временные записи в бюджете. */
FVM_Result fvm_swf_store_scene_labels(FVM_Object &frames, const unsigned char *data, size_t size,
                                     unsigned int total, size_t *remaining);
#endif
