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


/* [GC:] EN: Coerce and write a rooted value to a captured slot. init permits a const's first write.
 * RU: Преобразовать и записать удерживаемое значение в захваченный слот. init разрешает первую запись const. */
FVM_Result write_capture(const FVM_AVM2Movie &movie, FVM_Object *scope, size_t slot, const FVM_Value &value, bool init);
}
#endif
