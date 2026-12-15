/* Copyright (c) 2026 bhgv
 * [GC:] EN: Present the host-owned SWF stage to AS3 without modifying the native tree.
 * RU: Предоставить AS3 сцену хоста без изменения нативного дерева.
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


/* EN: Borrow the root child of the active Stage, or null if replaced.
 * RU: Заимствовать корневого потомка активного Stage, иначе вернуть ноль. */
FVM_Object *stage_document(FVM_Object &stage);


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


/* EN: Read a supported Stage property using the current host state.
 * RU: Прочитать поддерживаемое свойство Stage из состояния хоста. */
FVM_Result read_stage(FVM_Object &stage, const FVM_Value &name, FVM_Value &out);


/* [GC:] EN: Set the focus or viewport policy of stage. Focus handlers share the writer's work,
 * available bytes and next call depth. Propagate conversion and handler failures.
 * RU: Изменить фокус или политику области stage. Обработчики фокуса используют общий
 * бюджет работы, доступные байты и глубину следующего вызова. Передать ошибки преобразования и обработчиков. */
FVM_Result write_stage(FVM_Object &stage, const FVM_Value &name, const FVM_Value &value,
                       FVM_ExecutionWorkScope &work, size_t available, unsigned int depth);
}
#endif
