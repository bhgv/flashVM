/* Copyright (c) 2026 bhgv
 * EN: Track trusted input and the host's confirmed Stage display mode.
 * RU: Отслеживать доверенный ввод и подтверждённый хостом режим Stage.
 */
#ifndef FVM_AVM2_STAGE_FULLSCREEN_HPP
#define FVM_AVM2_STAGE_FULLSCREEN_HPP /* Private Stage fullscreen integration. */
#include "names.hpp"

class FVM_ExecutionWorkScope;

namespace fvm_avm2
{
struct FullscreenState;


/* [GC:] EN: Grant fullscreen entry only during an actual host mouse or key dispatch.
 * RU: Разрешать вход в полноэкранный режим только при доставке ввода хоста. */
class FullscreenGesture
{
    FullscreenState *state_; /* Borrowed from the Stage rooted by the input dispatcher. */
    bool previous_;         /* Previous authorization restored on return. */

    FullscreenGesture(const FullscreenGesture &);
    FullscreenGesture &operator=(const FullscreenGesture &);

  public:


    /* EN: Record whether the current native dispatch can authorize entry.
     * RU: Отметить, может ли текущая нативная доставка разрешить переход. */
    FullscreenGesture(FVM_Object &stage, bool enabled);


    /* EN: Restore the enclosing dispatch's authorization.
     * RU: Восстановить разрешение внешнего вызова. */
    ~FullscreenGesture();
};


/* [GC:] EN: Read or assign a recognized fullscreen member. Unknown names return NOT_FOUND.
 * RU: Прочитать или записать свойство полноэкранного режима. Неизвестное имя даёт NOT_FOUND. */
FVM_Result read_fullscreen(FVM_Object &stage, FVM_Object *caller, const FVM_Value &name, FVM_Value &out);
FVM_Result write_fullscreen(FVM_Object &stage, FVM_Object *caller, const FVM_Value &name, FVM_Value value);


/* [GC:] EN: Dispatch the confirmed FullScreenEvent before a fresh presentation.
 * RU: Доставить подтверждённое FullScreenEvent перед новым выводом. */
FVM_Result fullscreen_event(FVM_Object &stage, FVM_ExecutionWorkScope &work);
}
#endif
