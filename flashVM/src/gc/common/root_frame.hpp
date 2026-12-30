/* Copyright (c) 2026 bhgv
 * [GC:] EN: Link one owner's temporary roots to the active collector chain.
 * RU: Связать временные корни владельца с активной цепочкой сборщика.
 */
#ifndef FVM_GC_ROOT_FRAME_HPP
#define FVM_GC_ROOT_FRAME_HPP /* Shared live frame description. */

#include "../../details/hash_table.hpp"
#include "../../details/vector.hpp"
#include "flashvm/value.h"

class FVM_GCReferencePages; /* Borrowed tracing projection, if available. */


/* [GC:] EN: Expose borrowed roots for one linked owner scope.
 * RU: Опубликовать заимствованные корни одной связанной области владельца. */
struct FVM_GCRootFrame
{
    FVM_GCRootFrame *previous;                             /* Parent frame in this context. */
    const fvm_detail::vector<FVM_Value> *stack;            /* Temporary operand or register values. */
    fvm_detail::map<fvm_detail::string, FVM_Value> *locals; /* Named locals, when present. */
    FVM_Object *receiver;                                 /* Optional directly retained receiver. */
    const FVM_GCReferencePages *published;                 /* Optional reference version of stack. */


    /* [GC:] EN: Start with no roots or parent. / RU: Создать кадр без родителя и корней. */
    FVM_GCRootFrame() : previous(0), stack(0), locals(0), receiver(0), published(0)
    {
    }
};
#endif
