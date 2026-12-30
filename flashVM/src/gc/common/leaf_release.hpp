/* Copyright (c) 2026 bhgv
 * [GC:] EN: Identify native destruction that needs no owning VM state.
 * RU: Определить нативное освобождение, не требующее состояния ВМ.
 */
#ifndef FVM_GC_LEAF_RELEASE_HPP
#define FVM_GC_LEAF_RELEASE_HPP /* Private collector resource policy. */
#include "flashvm/flashvm.h"


/* [GC:] EN: Check whether object has no owner-affine resource release.
 * Only audited built-in callbacks may be called on a detached object.
 * RU: Проверить, допускает ли ресурс object освобождение вне владельца.
 * На отсоединённом объекте допускаются только проверенные встроенные функции. */
bool fvm_gc_leaf_release(const FVM_Object &object);


/* [GC:] EN: Recognize the destructor of a private native index on object.
 * RU: Распознать деструктор частного нативного индекса объекта. */
bool fvm_ref_leaf_release(const FVM_Object &object);

namespace fvm_avm2
{


/* [GC:] EN: Recognize a compiled pattern with no VM-owned allocations.
 * RU: Распознать скомпилированный шаблон без памяти, принадлежащей VM. */
bool regex_leaf_release(const FVM_Object &object);
}
#endif
