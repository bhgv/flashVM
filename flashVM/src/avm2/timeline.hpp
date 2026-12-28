/* Copyright (c) 2026 bhgv
 * EN: Bind AS3 timeline controls, frame scripts and frame listeners to MovieClip.
 * RU: Связать управление кадрами, кадровые скрипты и слушателей AS3 с MovieClip.
 */
#ifndef FVM_AVM2_TIMELINE_HPP
#define FVM_AVM2_TIMELINE_HPP
#include "names.hpp"

class FVM_ExecutionWorkScope; /* Shared budget of playback and nested calls. */

namespace fvm_avm2
{
class Activation; /* Coerces the arguments of a script call. */


/* EN: Report the formal arity of a native timeline or listener member.
 * RU: Вернуть формальное число параметров метода таймлайна или слушателей. */
size_t timeline_arity(const FVM_Value &name, bool movieclip);


/* [GC:] EN: Run frame's callback on retained clip and data with the shared work budget.
 * Departing clips retain this callback after their enclosing timeline removes them.
 * RU: Выполнить обработчик frame у удерживаемого clip с данными data и общим бюджетом.
 * Уходящие клипы сохраняют этот вызов после удаления родительским таймлайном. */
FVM_Result dispatch_frame_script(FVM_Object &clip, FVM_Object &data, unsigned long frame,
                                 bool departing, FVM_ExecutionWorkScope &work);


/* EN: Convert and execute native timeline operations in an active AVM2 frame.
 * RU: Преобразовывать аргументы и исполнять операции в активном кадре AVM2. */
class TimelineOperation
{
    Activation &frame_; /* Live AS3 stack and shared execution budget. */

    /* [GC:] EN: Validate all zero-based index/Function pairs before installing.
     * RU: Проверить все пары индекс/Function перед установкой. */
    FVM_Result register_scripts(FVM_Object &clip, size_t count, const FVM_Value *args);

  public:


    /* EN: Borrow the active frame. / RU: Заимствовать активный кадр. */
    explicit TimelineOperation(Activation &frame) : frame_(frame)
    {
    }


    /* [GC:] EN: Stop the accessible MovieClip subtree of clip on the calling
     * movie's FP11.8+ profile; count must be zero. Return undefined on success.
     * RU: Остановить доступное поддерево MovieClip от clip для профиля
     * вызывающего FP11.8+; count равен нулю. При успехе вернуть undefined. */
    FVM_Result stop_all(FVM_Object &clip, size_t count, FVM_Value &out);


    /* EN: Dispatch a counted method name over rooted positional operands.
     * RU: Вызвать метод по точному имени с укоренёнными позиционными операндами. */
    FVM_Result call(FVM_Object &clip, const FVM_Value &name, size_t count, const FVM_Value *args, FVM_Value &out);
};
}
#endif
