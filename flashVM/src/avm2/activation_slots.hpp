/* Copyright (c) 2026 bhgv
 * [GC:] EN: Resolve typed members of managed AVM2 activation scopes.
 * RU: Разрешать типизированные члены управляемых областей активации AVM2.
 */
#ifndef FVM_AVM2_ACTIVATION_SLOTS_HPP
#define FVM_AVM2_ACTIVATION_SLOTS_HPP
#include "activation.hpp"

namespace fvm_avm2
{


/* EN: Check whether value holds a captured scope in movie's domain.
 * RU: Проверить принадлежность захваченной области value домену movie. */
bool activation_scope(const FVM_AVM2Movie &movie, const FVM_Value &value);


/* EN: Find a capture layout and its half-open range of fixed slots.
 * RU: Найти раскладку захвата и её полуоткрытый диапазон фиксированных слотов. */
size_t capture_layout(const FVM_Object *scope);
void capture_slots(const FVM_AVM2Movie &movie, size_t layout, size_t &first, size_t &end);


/* EN: Read a stored capture, including an initialized const.
 * RU: Прочитать сохранённый захват, включая инициализированную константу. */
const FVM_Value *stored_capture(const FVM_Object *scope, size_t slot);


/* EN: Report whether the worker omitted this owner-only value at launch.
 * RU: Проверить, был ли пропущен принадлежащий владельцу слот при запуске. */
bool isolated_capture(const FVM_Object *scope, size_t slot);


/* [GC:] EN: Allocate an empty scope and restore a verified value from a worker snapshot.
 * RU: Выделить пустую область и восстановить проверенное значение из снимка потока. */
FVM_Result create_activation_scope(FVM_AVM2Movie &movie, size_t layout, FVM_Object *&out);
void store_capture(FVM_Object *scope, size_t slot, const FVM_Value &value, bool isolated = false);


/* EN: Resolve a verified scope's member by slot ID or linked QName under script's budget.
 * RU: Разрешить член проверенной области по номеру или QName с бюджетом script. */
FVM_Result activation_slot(Script &script, FVM_Object *scope, size_t id, const Property *name, size_t &slot);


/* EN: Copy a captured value or its linked default to out. Return UNSUPPORTED
 * for a slot whose owner-only value could not be copied into this worker.
 * RU: Скопировать захваченное значение или умолчание в out. Вернуть UNSUPPORTED,
 * если значение владельца нельзя было перенести в рабочий поток. */
FVM_Result read_capture(const FVM_AVM2Movie &movie, FVM_Object *scope, size_t slot, FVM_Value &out);


/* EN: Distinguish property writes from positional writes by the activation's method.
 * RU: Различать запись свойства и запись по номеру методом активации. */
enum CaptureWrite
{
    AssignCapture,       /* setproperty requires a mutable trait. */
    InitializeCapture,   /* initproperty also permits a const's first write. */
    WriteOwnCaptureSlot /* setslot may set the method's own slot by index. */
};


/* [GC:] EN: Coerce and write rooted value into slot of scope in script. Mode governs const writes.
 * RU: Преобразовать и записать удерживаемое value в слот scope в script. Режим определяет запись const. */
FVM_Result write_capture(Script &script, FVM_Object *scope, size_t slot, const FVM_Value &value, CaptureWrite mode);


/* [GC:] EN: Capture a writable slot in scope by counted name into out under context's work budget.
 * Lexical callers may resolve one short name across namespaces. Explicit targets require public names.
 * RU: Захватить изменяемый слот scope по точному имени в out с учётом бюджета context.
 * Лексический вызов разрешает одно краткое имя среди пространств имён. Явной цели нужно открытое имя. */
FVM_Result capture_activation_ref(FVM_Context *context, FVM_Object &scope, const FVM_Value &name, FVM_Value &out,
                                  bool lexical = false);


/* [GC:] EN: Retain the checked activation slot's type on a Ref to its stored index.
 * RU: Сохранить тип проверенного слота активации в Ref на его индекс хранения. */
FVM_Result capture_activation_index(const FVM_AVM2Movie &movie, FVM_Object &storage,
                                   unsigned long index, size_t slot, FVM_Value &out);
}
#endif
