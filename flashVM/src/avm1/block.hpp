/* FlashVM: internal AVM1 action blocks bounded by SWF tag/frame record lengths. */
#ifndef FVM_AVM1_BLOCK_HPP
#define FVM_AVM1_BLOCK_HPP /* Guard for private bounded-block entry points. */
#include "flashvm/avm1.h"
#include "../core/debug_origin.h"


/* Validate complete records; an explicit ActionEnd is optional at the exact block boundary. */
FVM_Result fvm_avm1_inspect_block(const void *, size_t, FVM_AVM1Info *);


/* EN: Execute size bytes with the retained receiver, allowing an implicit End.
 * The optional origin describes their exact location in a canonical SWF.
 * RU: Выполнить size байтов с удержанным receiver, допуская неявный End.
 * Необязательный origin указывает точное положение в каноническом SWF. */
FVM_Result fvm_avm1_execute_block_receiver(FVM_Context *context, const void *data, size_t size, FVM_Object *receiver,
    const FVM_DebugOrigin *origin = 0);


/* Validate terminated loaded actions with runtime register semantics. */
FVM_Result fvm_avm1_inspect_loaded(const void *, size_t, FVM_AVM1Info *);
#endif
