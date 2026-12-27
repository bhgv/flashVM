/* Copyright (c) 2026 bhgv
 * EN: Expose named SWF 9 scenes and resolve AS3 frame addresses.
 * RU: Предоставлять именованные сцены SWF 9 и разрешать адреса кадров AS3.
 */
#ifndef FVM_AVM2_TIMELINE_SCENES_HPP
#define FVM_AVM2_TIMELINE_SCENES_HPP
#include "names.hpp"

class FVM_ExecutionWorkScope; /* Shared budget for scanning and publishing metadata. */

namespace fvm_avm2
{


/* EN: Match a public MovieClip scene or frame property.
 * RU: Распознать публичное свойство кадра или сцены MovieClip. */
bool has_timeline_property(const FVM_Value &name);


/* EN: Detect the FP11 read-only play flag on an authenticated MovieClip.
 * RU: Распознать флаг воспроизведения FP11 только для подлинного MovieClip. */
bool movieclip_playing_property(FVM_Object *clip, const FVM_Value &name, unsigned int version);


/* [GC:] EN: Read a MovieClip property or make a rooted snapshot of its metadata.
 * RU: Прочитать свойство MovieClip или создать удерживаемый снимок его метаданных. */
FVM_Result read_timeline_property(FVM_Object &clip, const FVM_Value &name, FVM_ExecutionWorkScope &work, FVM_Value &out);


/* EN: Resolve an already coerced address and optional scene using retained clip data.
 * On success out is an absolute one-based native frame; missing names return FVM_NOT_FOUND.
 * RU: Разрешить преобразованный адрес и необязательную сцену по данным клипа.
 * При успехе out содержит абсолютный кадр с единицы, неизвестное имя даёт FVM_NOT_FOUND. */
FVM_Result resolve_scene_frame(FVM_Object &clip, FVM_Object &data, const FVM_Value &address, const FVM_Value &scene,
                               FVM_ExecutionWorkScope &work, FVM_Value &out);


/* EN: Resolve the first frame of the scene in the given direction, or zero without scenes.
 * RU: Найти первый кадр сцены в заданном направлении, иначе ноль при отсутствии сцен. */
FVM_Result adjacent_scene_frame(FVM_Object &clip, FVM_Object &data, bool forward, unsigned long &out);


/* [GC:] EN: Construct a Scene retaining the supplied label snapshot.
 * RU: Создать Scene с переданным снимком меток. */
FVM_Result make_scene(FVM_Context *context, const FVM_Value &name, double frames, FVM_Object *labels,
                      FVM_Value &out);


/* [GC:] EN: Construct a FrameLabel from converted, rooted values in the owner.
 * RU: Создать FrameLabel из преобразованных удерживаемых значений у владельца. */
FVM_Result make_frame_label(FVM_Context *context, const FVM_Value &name, const FVM_Value &frame, FVM_Value &out);


/* EN: Return one of the readonly properties of a Scene or FrameLabel snapshot.
 * RU: Вернуть одно из свойств снимка Scene или FrameLabel, доступных только для чтения. */
FVM_Result read_scene_object(FVM_Context *context, const FVM_Value &value, const FVM_Value &name, FVM_Value &out);
}
#endif
