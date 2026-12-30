/* Copyright (c) 2026 bhgv
 * [GC:] EN: Recognize the built-in geometry and text destructors by identity.
 * RU: Распознавать встроенные деструкторы геометрии и текста по идентичности.
 */
#include "leaf_release.hpp"
#include "../../core/runtime.hpp"
#include "../../standard/movieclip_path_hull.hpp"
#include "../../standard/text_state.hpp"


/* [GC:] EN/RU: See leaf_release.hpp. / См. leaf_release.hpp. */
bool fvm_gc_leaf_release(const FVM_Object &object)
{
    return !object.release_resource || fvm_movieclip_path::retained_hull(object) || fvm_textfield_leaf_release(object);
}
