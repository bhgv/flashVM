/* Copyright (c) 2026 bhgv
 * EN: Keep the clipboard gesture scoped to owner input dispatch.
 * RU: Ограничить разрешение буфера обмена доставкой нативного ввода.
 */
#ifndef FVM_AVM2_PLAYER9_INPUT_SCOPE_HPP
#define FVM_AVM2_PLAYER9_INPUT_SCOPE_HPP
#include "../core/runtime.hpp"

namespace fvm_avm2
{


/* EN: Track a trusted input chain separately from redraw or timer eligibility.
 * RU: Учитывать доверенный ввод отдельно от перерисовки и таймеров. */
class Player9InputScope
{
    FVM_Context &context_;  /* Borrowed owner throughout dispatch. */
    const bool previous_;  /* Inherited permission restored on every return. */
    Player9InputScope(const Player9InputScope &);
    Player9InputScope &operator=(const Player9InputScope &);

  public:


    /* EN: Grant access during an admitted native action. / RU: Разрешить доступ на время нативного действия. */
    Player9InputScope(FVM_Context &context, bool admitted) : context_(context), previous_(context.player9_input_gesture)
    {
        context_.player9_input_gesture = previous_ || admitted;
    }


    /* EN: Restore the enclosing gesture. / RU: Восстановить разрешение внешнего вызова. */
    ~Player9InputScope()
    {
        context_.player9_input_gesture = previous_;
    }
};
}
#endif
