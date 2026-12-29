/* Copyright (c) 2026 bhgv
 * [GC:] EN: Present the host-owned SWF stage with its native display list.
 * RU: Предоставить сцену SWF хоста с нативным списком отображения.
 */
#ifndef FVM_AVM2_STAGE_HPP
#define FVM_AVM2_STAGE_HPP
#include "names.hpp"

class FVM_ExecutionWorkScope;

namespace fvm_avm2
{


/* EN: Match the same-context Stage resource.
 * RU: Распознать ресурс Stage текущего контекста. */
bool is_stage(FVM_Context *context, const FVM_Value &value);


/* EN: Match scale properties of the current Stage in the calling profile.
 * RU: Сопоставить свойства масштаба текущей Stage с профилем вызывающего. */
bool stage_scale_property(FVM_Object *clip, const FVM_Value &name, unsigned int version);


/* EN: Borrow the active Stage's original document, or null after replacement.
 * RU: Заимствовать исходный документ активной Stage либо вернуть ноль после замены. */
FVM_Object *stage_document(FVM_Object &stage);


/* [GC:] EN: Use the active Stage for host-wide operations on the document.
 * An isolated clip and a document without a Stage keep their original roots.
 * RU: Использовать активную Stage для операций хоста над документом.
 * Отдельный клип и документ без Stage сохраняют свои корни. */
FVM_Object *presented_scene(FVM_Context *context, FVM_Object *clip);


/* [GC:] EN: Borrow an existing Stage, or create it for the rooted context movie.
 * RU: Заимствовать существующий Stage или создать его для удерживаемого фильма. */
FVM_Result main_stage(FVM_Context *context, bool create, FVM_Object *&out);


/* EN: Return the physical parent or the borrowed parent during a timeline removal callback.
 * RU: Вернуть фактического родителя либо заимствованного родителя во время события удаления. */
FVM_Object *observable_display_parent(FVM_Object *child);


/* [GC:] EN: Return the parent or the document's Stage. Script reads use the observable removal link.
 * RU: Вернуть родителя либо Stage документа. Скриптовое чтение учитывает связь при удалении. */
FVM_Result display_parent(FVM_Object &display, FVM_Object *&out, bool script = false);


/* [GC:] EN: Read a display object's Stage or logical movie root.
 * RU: Прочитать Stage или логический корень фильма объекта сцены. */
FVM_Result display_stage_link(FVM_Object &display, bool stage, FVM_Value &out);


/* [GC:] EN: Read a Stage property using host state and the calling movie's source.
 * RU: Прочитать свойство Stage по состоянию хоста и источнику вызывающего фильма. */
FVM_Result read_stage(FVM_Object &stage, FVM_Object *caller, const FVM_Value &name, FVM_Value &out);


/* [GC:] EN: Report when the actual focus has been hidden from the calling movie.
 * RU: Сообщить, когда действительная цель фокуса скрыта от вызывающего фильма. */
FVM_Result stage_focus_inaccessible(FVM_Object &stage, FVM_Object *caller, FVM_Value &out);


/* EN: Request one RENDER broadcast for the current stage's next host presentation.
 * RU: Запросить одну рассылку RENDER при следующем выводе текущей сцены. */
FVM_Result invalidate_stage(FVM_Object &stage);


/* [GC:] EN: Deliver initial or changed native plane availability at the render
 * boundary of the rooted current Stage. Returns dispatch/allocation errors.
 * RU: Доставить начальную или изменённую доступность видеоплоскостей на границе
 * вывода укоренённой активной Stage. Возвращает ошибки выделения/доставки. */
FVM_Result stage_video_availability_event(FVM_Object &stage);


/* [GC:] EN: Deliver a pending render broadcast on the context owner.
 * RU: Доставить ожидающую рассылку перед выводом в потоке владельца. */
FVM_Result stage_render_event(FVM_Context *context);


/* [GC:] EN: Set the focus or viewport policy of stage. Focus handlers share the writer's work,
 * available bytes and next call depth. Propagate conversion and handler failures.
 * RU: Изменить фокус или политику области stage. Обработчики фокуса используют общий
 * бюджет работы, доступные байты и глубину следующего вызова. Передать ошибки преобразования и обработчиков. */
FVM_Result write_stage(FVM_Object &stage, FVM_Object *caller, const FVM_Value &name, const FVM_Value &value,
                       FVM_ExecutionWorkScope &work, size_t available, unsigned int depth, unsigned int version);
}
#endif
