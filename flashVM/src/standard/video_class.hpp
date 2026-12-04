/* Copyright (c) 2026 bhgv
 * EN: Native class staging and graph callback identities for AVM1 Video.
 * RU: Установка нативного класса и идентификаторы обработчиков AVM1 Video.
 */
#ifndef FVM_AVM1_VIDEO_CLASS_HPP
#define FVM_AVM1_VIDEO_CLASS_HPP /* Guard Video class declarations. */
#include "../core/runtime.hpp"
#include "movieclip_storage.hpp"

#define FVM_VIDEO_CLASS_VERSION 0x0080U /* Global Video first visible in SWF 6. */

/* [GC:] EN: Stage the Video constructor with its ordinary Object prototype.
 * RU: Подготовить конструктор Video с обычным прототипом Object. */
FVM_Result fvm_video_stage(FVM_Context *context, fvm_movieclip_storage::Properties &globals);

/* [GC:] EN: Bind the current Video prototype to the placed clip and initialize its lazy properties.
 * RU: Связать текущий прототип Video с размещённым объектом и установить отложенные свойства. */
FVM_Result fvm_video_bind(FVM_Object *clip);

/* EN: Encode a portable Video callback. / RU: Закодировать переносимый обработчик Video. */
unsigned long fvm_video_callback_id(FVM_NativeFunction callback);

/* EN: Restore a portable Video callback. / RU: Восстановить переносимый обработчик Video. */
FVM_NativeFunction fvm_video_callback_from_id(unsigned long id);
#endif
