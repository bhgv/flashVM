/* Copyright (c) 2026 bhgv
 * [GC:] EN: Cancel load work when an AVM2 movie or a Loader ancestor is retired.
 * RU: Отменять загрузки при выгрузке фильма AVM2 или одного из его Loader.
 */
#ifndef FVM_AVM2_LOADER_SCOPE_HPP
#define FVM_AVM2_LOADER_SCOPE_HPP
#include "flashvm/value.h"

namespace fvm_avm2
{


/* [GC:] EN: Link the loaded clip's lifetime below origin. Bind an explicit target when supplied.
 * AVM1 children do not use an ABC domain or a lifetime token.
 * RU: Связать срок жизни загруженного клипа с источником. При наличии связать target.
 * Потомки AVM1 не используют домен ABC и токен. */
FVM_Result link_load_scope(FVM_Object *clip, FVM_Object *origin, FVM_Object *target);


/* [GC:] EN: Invalidate pending work owned by clip's domain or its loaded descendants.
 * RU: Отменить ожидающие запросы домена clip и загруженных потомков. */
void retire_load_scope(FVM_Object *clip);


/* EN: Check both the native movie root binding and the loader lifetime chain.
 * RU: Проверить нативную привязку корня фильма и срок жизни его загрузчиков. */
bool loader_scope_active(FVM_Object *domain);
}
#endif
