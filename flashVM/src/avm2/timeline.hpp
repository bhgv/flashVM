/* Copyright (c) 2026 bhgv
 * EN: Bind AS3 timeline controls, frame scripts and frame listeners to MovieClip.
 * RU: Связать управление кадрами, кадровые скрипты и слушателей AS3 с MovieClip.
 */
#ifndef FVM_AVM2_TIMELINE_HPP
#define FVM_AVM2_TIMELINE_HPP
#include "names.hpp"

class FVM_ExecutionWorkScope; /* Shared budget of playback and nested calls. */
class FVM_NativeCallGuard;    /* Collector barrier of the display traversal. */

namespace fvm_avm2
{
class Activation; /* Coerces the arguments of a script call. */


/* EN: Report the formal arity of a native timeline or listener member.
 * RU: Вернуть формальное число параметров метода таймлайна или слушателей. */
size_t timeline_arity(const FVM_Value &name, bool movieclip);


/* EN: Return the frame's most recent label, or null when absent.
 * RU: Вернуть последнюю метку текущего кадра, иначе null. */
FVM_Result read_frame_label(FVM_Object &clip, FVM_Value &out);


/* [GC:] EN: Borrow clip and its checked data under the traversal guard. Root
 * the callback state before opening the barrier to dispatch the tick and frame script.
 * RU: Заимствовать clip и проверенные данные под барьером обхода.
 * Удержать состояние обработчиков перед исполнением события и скрипта. */
FVM_Result dispatch_timeline(FVM_Object &clip, FVM_Object &data, unsigned long frame, bool entered,
                             FVM_ExecutionWorkScope &work, FVM_NativeCallGuard &guard);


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


    /* EN: Dispatch a counted method name over rooted positional operands.
     * RU: Вызвать метод по точному имени с укоренёнными позиционными операндами. */
    FVM_Result call(FVM_Object &clip, const FVM_Value &name, size_t count, const FVM_Value *args, FVM_Value &out);
};
}
#endif
