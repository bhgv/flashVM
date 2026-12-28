/* Copyright (c) 2026 bhgv
 * EN: Private installation interface for the AVM1 Stage namespace.
 * RU: Внутренний интерфейс установки пространства имён Stage AVM1.
 */
#ifndef FVM_STAGE_AVM1_HPP
#define FVM_STAGE_AVM1_HPP /* Guard the Stage installation interface. */

#include "../core/runtime.hpp"

#define FVM_STAGE_SWF5 0x0040U /* Stage namespace visibility starts at SWF5. */


/* EN: Prepare the rooted Stage object for the context and attach its staged Object prototype.
 * RU: Подготовить Stage с корнем для контекста и присоединить подготовленный прототип Object. */
FVM_Result fvm_prepare_avm1_stage(FVM_Context *, FVM_Object *stage, FVM_Object *object_prototype);

/* EN: Read the same logical pixel extent as the Stage width/height getter.
 * Owner thread, context must be valid; no guest callback.
 * RU: Прочитать логический размер как Stage.width/height.
 * Поток владельца, контекст действителен; без гостевого callback. */
double fvm_stage_logical_extent(FVM_Context *context, bool horizontal);

#endif
