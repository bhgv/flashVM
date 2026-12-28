/* Copyright (c) 2026 bhgv
 * [GC:] EN: Bind Stage-owned managed video handles to existing host planes.
 * RU: Связать управляемые видеообъекты Stage с плоскостями хоста.
 */
#ifndef FVM_AVM2_STAGE_VIDEO_OBJECTS_HPP
#define FVM_AVM2_STAGE_VIDEO_OBJECTS_HPP
#include "names.hpp"

namespace fvm_avm2
{


/* EN: Admit Stage.stageVideos for the calling movie's profile (or native host).
 * RU: Допустить Stage.stageVideos по профилю вызывающего фильма (либо хоста). */
bool stage_video_visible(FVM_Object &stage, FVM_Object *caller);


/* [GC:] EN: Return a new typed vector snapshot with cached Stage-owned handles.
 * stage/caller remain rooted; cross-sandbox access is denied.
 * RU: Вернуть новый типизированный вектор с объектами Stage; stage/caller
 * удерживаются; доступ из другой области безопасности запрещён. */
FVM_Result read_stage_videos(FVM_Object &stage, FVM_Object *caller, FVM_Value &out);


/* [GC:] EN: Erase managed handle edges for removed planes before shrink/reset.
 * Does not call script, allocate or drop any external guest references.
 * RU: Удалить управляемые связи удаляемых плоскостей до уменьшения/сброса.
 * Без вызова скрипта, выделения памяти или удаления внешних ссылок гостя. */
void retire_stage_video_handles(FVM_Context *context, unsigned int first);


/* [GC:] EN: Notify existing handles on rooted stage of initial/changed CPU
 * picture availability. No events from decoder callbacks. Handle retirement
 * during dispatch skips obsolete receivers; return allocation/dispatch error.
 * RU: Уведомить объекты удерживаемой stage о начальной/изменившейся
 * готовности CPU-кадра. Без событий из callback декодера. Удалённые объекты
 * пропускаются; вернуть ошибку выделения или доставки. */
FVM_Result stage_video_render_state_events(FVM_Object &stage);


/* [GC:] EN: Read or set a field of the live rooted handle, returning NOT_FOUND
 * for unrelated names. Geometry is copied; failures leave placement unchanged.
 * RU: Читать или изменять поле удерживаемого живого объекта; NOT_FOUND для
 * иных имён. Геометрия копируется; ошибки не меняют размещение. */
FVM_Result read_stage_video(FVM_Object &handle, const FVM_Value &name, FVM_Value &out);
FVM_Result write_stage_video(FVM_Object &handle, const FVM_Value &name, const FVM_Value &value);


/* EN: Resolve the live plane of a rooted handle, or raise IllegalOperationError.
 * RU: Найти живую плоскость удерживаемого объекта либо создать IllegalOperationError. */
FVM_Result stage_video_require_live(FVM_Object &handle, unsigned int &index);


/* EN: Recognize a hidden camera attachment method by the active calling profile.
 * RU: Распознать скрытый метод привязки камеры по активному профилю вызова. */
bool stage_video_camera_denied(FVM_Context *context, const FVM_Value &name);


/* EN: Recognize exact method names admitted by the active caller, not the receiver.
 * RU: Распознать точные имена методов, допущенные вызывающим фильмом. */
bool stage_video_method(FVM_Context *context, const FVM_Value &name);


/* EN: Recognize fixed traits without invoking a getter or allocating a bound method.
 * RU: Распознать фиксированные трейты без вызова getter и выделения метода. */
bool stage_video_member(FVM_Context *context, const FVM_Value &name);


/* [GC:] EN: Attach/detach a rooted same-context typed NetStream or authorized Camera to a live handle.
 * count/args are the current activation's rooted operands; no device call.
 * RU: Привязать/отвязать удерживаемый NetStream или разрешённую Camera того же контекста к живому
 * объекту. count/args — удерживаемые операнды текущего кадра; без вызова устройства. */
FVM_Result call_stage_video(FVM_Object &handle, const FVM_Value &name, size_t count,
                            const FVM_Value *args, FVM_Value &out);
}
#endif
