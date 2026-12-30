/* Copyright (c) 2026 bhgv
 * [GC:] EN: Recognize worker-safe built-in destructors by identity.
 * RU: Распознавать встроенные деструкторы, безопасные в потоке GC.
 */
#include "leaf_release.hpp"
#include "../../core/runtime.hpp"
#include "../../avm2/vector_value.hpp"
#include "../../standard/movieclip_path_hull.hpp"
#include "../../standard/text_state.hpp"
#include "../../standard/bitmap_state.hpp"
#include "../../core/movie_debug/preview_jobs.hpp"
#include "../../core/native_lease_internal.hpp"
#include <cstdlib>


/* [GC:] EN/RU: See leaf_release.hpp. / См. leaf_release.hpp. */
bool fvm_gc_leaf_release(const FVM_Object &object)
{
    return !object.release_resource || fvm_movieclip_path::retained_hull(object) ||
        fvm_textfield_leaf_release(object) || fvm_avm2::vector_leaf_release(object) ||
        fvm_bitmap_leaf_release(object) || fvm_preview_leaf_release(object) || fvm_debug_preview_leaf_release(object) ||
        fvm_native_lease_leaf_release(object) || fvm_ref_leaf_release(object) || fvm_avm2::regex_leaf_release(object) ||
        object.release_resource == std::free;
}
