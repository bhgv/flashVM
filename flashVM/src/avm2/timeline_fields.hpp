/* Copyright (c) 2026 bhgv
 * [GC:] EN: Bind explicitly named placements to public AS3 instance fields.
 * RU: Связывать явно именованные размещения с открытыми полями экземпляра AS3.
 */
#ifndef FVM_AVM2_TIMELINE_FIELDS_HPP
#define FVM_AVM2_TIMELINE_FIELDS_HPP
#include "names.hpp"

struct FVM_AVM2Movie;

namespace fvm_avm2
{
class Script; /* Owner domain and execution budget for construction. */


/* [GC:] EN: Record the borrowed SWF placement name on its retained native state.
 * RU: Записать заимствованное имя размещения SWF в удерживаемое состояние. */
void note_timeline_name(FVM_Object &data, const FVM_Value &name);


/* EN: Check whether child has an explicit authored placement name.
 * RU: Проверить наличие авторского имени размещения у child. */
bool has_timeline_name(FVM_Object &child);


/* [GC:] EN: Publish compatible public slots for constructed children. Clear
 * previously supplied slots whose placement is gone. Borrow clip and script.
 * RU: Опубликовать совместимые открытые слоты построенных потомков. Очистить
 * слоты исчезнувших размещений. clip и script заимствуются. */
FVM_Result sync_timeline_fields(Script &script, FVM_Object &clip);


/* [GC:] EN: Clear only the automatic slot for a child just unlinked from container.
 * RU: Снять автоматическую привязку только что отсоединённого потомка container. */
void clear_timeline_field(FVM_Object &container, FVM_Object &child, FVM_AVM2Movie &movie);
}
#endif
