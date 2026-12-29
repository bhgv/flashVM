/* Copyright (c) 2026 bhgv
 * [GC:] EN: Owner-poll delivery of GameInput connection transitions.
 * RU: Доставка изменений подключений GameInput в опросе владельца.
 */
#ifndef FVM_AVM2_GAME_INPUT_EVENTS_HPP
#define FVM_AVM2_GAME_INPUT_EVENTS_HPP /* Internal declaration guard / Защита объявления. */
#include "flashvm/flashvm.h"

class FVM_ExecutionWorkScope;

namespace fvm_avm2
{


/* [GC:] EN: Register a newly constructed rooted GameInput source. The source
 * owns the native observer, which never roots the source; OOM leaves it unlinked.
 * RU: Зарегистрировать новый удерживаемый GameInput. Источник владеет
 * наблюдателем, который не удерживает источник; при OOM записи нет. */
FVM_Result observe_game_input(FVM_Object &source);


/* [GC:] EN: Compare live connection snapshots with each subscribed source's
 * last delivered state; consume each transition before invoking its listener.
 * Caller owns the dispatch guard and shared work budget. No native driver runs.
 * RU: Сравнить живой снимок с последним доставленным состоянием каждого
 * подписанного источника; учесть переход до вызова. Вызывающий владеет
 * защитой доставки и общим бюджетом. Не вызывает нативный драйвер. */
FVM_Result poll_game_input(FVM_Context *context, FVM_ExecutionWorkScope &work);


/* [GC:] EN: Deliver at most one CHANGE per enabled control at an actual
 * movieclip tick. The caller roots the scene and owns the shared work budget.
 * RU: Доставить максимум один CHANGE на включённый контрол за тик клипа.
 * Вызывающий удерживает сцену и владеет общим бюджетом работы. */
FVM_Result frame_game_input_changes(FVM_Context *context, FVM_ExecutionWorkScope &work);
}
#endif
