/* Copyright (c) 2026 bhgv
 * [GC:] EN: Rebuild private application scopes from parent links and retained plan identities.
 * RU: Воссоздавать частные области приложений по связям и точным удерживаемым планам.
 */
#ifndef FVM_AVM2_WORKER_GROUPS_HPP
#define FVM_AVM2_WORKER_GROUPS_HPP
#include "../details/vector.hpp"
#include "flashvm/value.h"

struct FVM_AVM2Movie; /* Verified plan at the start of a source domain chain. */
class FVM_ExecutionWorkScope; /* Shared budget of the current transfer. */

namespace fvm_avm2
{


/* [GC:] EN: Append the source facade and its parents to the caller's rooted vector.
 * RU: Добавить представление источника и родителей в удерживаемый вектор вызывающего. */
FVM_Result worker_scope_chain(const FVM_AVM2Movie &source, fvm_detail::vector<FVM_Value> &scopes,
                              FVM_ExecutionWorkScope &work);


/* [GC:] EN: Restore private facades in parent order into the rooted scopes vector.
 * RU: Восстановить закрытые представления по порядку предков в удерживаемом векторе scopes. */
FVM_Result restore_worker_groups(const fvm_detail::vector<size_t> &parents, FVM_Context *context,
                                 fvm_detail::vector<FVM_Value> &scopes, size_t &available,
                                 FVM_ExecutionWorkScope &work);
}
#endif
