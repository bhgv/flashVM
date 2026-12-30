/* Copyright (c) 2026 bhgv
 * [GC:] EN: Trace the dense values or publish their reference versions.
 * RU: Обходить плотные значения или публиковать версии их ссылок.
 */
#include "vector_value.hpp"
#include "../core/runtime.hpp"
#include "../gc/common/edges.hpp"

namespace fvm_avm2
{


/* [GC:] EN/RU: See vector_value.hpp. / См. vector_value.hpp. */
size_t vector_edges(const FVM_Object *object, bool versions)
{
    const VectorValue *vector = object->resource_kind == FVM_RESOURCE_AVM2_VECTOR ?
        static_cast<const VectorValue *>(object->resource) : 0;
    return !vector ? 0 : versions && vector->elements.references().valid() ? 1 : vector->elements.size();
}


/* [GC:] EN/RU: See vector_value.hpp. / См. vector_value.hpp. */
void visit_vector(const FVM_Object *object, const FVM_GCVisitor &visitor)
{
    const VectorValue &vector = *static_cast<const VectorValue *>(object->resource);
    if (visitor.publish(vector.elements.references()))
    {
        return;
    }
    for (size_t i = 0; i < vector.elements.size(); ++i)
    {
        visitor.value(vector.elements[i]);
    }
}


}
