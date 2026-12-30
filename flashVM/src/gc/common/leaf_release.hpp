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
#endif
