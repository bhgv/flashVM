/* FlashVM: managed AS2 Rectangle bounds, derived Point properties and graph-safe factories. */
#include "rectangle_state.hpp"
#include "inheritance.hpp"
#include "../core/native_call_guard.hpp"
#include "flashvm/execution.h"
#include "flashvm/property.h"
#include "flashvm/standard.h"
#include <cmath>
#include <cstring>

namespace
{
using namespace fvm_geometry_detail;
const char *const names[] = {"x", "y", "width", "height"};


/* [GC:] Create a captured Rectangle, optionally dispatching its public default initializer. */
FVM_Result rectangle(FVM_Context *c, void *bindings, const FVM_Value *values, FVM_Value *out)
{
    FVM_Object *klass = 0;
    FVM_Result r = captured_class(c, bindings, "Rectangle", klass);
    if (r != FVM_OK)
    {
        return r;
    }
    r = create(c, klass, FVM_GEOMETRY_RECTANGLE, names, values ? 4 : 0, values, 0, out);
    if (r == FVM_OK && !values)
    {
        FVM_Value ignored;
        r = fvm_object_call(c, out->object, "setEmpty", 0, 0, &ignored);
    }
    return r;
}


/* Initialize raw constructor arguments; no arguments call the public setEmpty method. */
FVM_Result
constructor(FVM_Context *c, FVM_Object *, unsigned int argc, const FVM_Value *args, FVM_Value *out, void *userdata)
{
    FVM_Value values[4];
    for (unsigned int i = 0; i < 4; ++i)
    {
        values[i] = argument(argc, args, i);
    }
    FVM_Result r = create(c, (FVM_Object *)userdata, FVM_GEOMETRY_RECTANGLE, names, argc ? 4 : 0, values, 0, out);
    if (r == FVM_OK && !argc)
    {
        FVM_Value ignored;
        r = fvm_object_call(c, out->object, "setEmpty", 0, 0, &ignored);
    }
    return r;
}


/* Read/coerce one public coordinate without observing unrelated fields. */
FVM_Result number(FVM_Context *c, FVM_Object *o, const char *name, double &n)
{
    FVM_Value v;
    FVM_Result r = fvm_object_get(c, o, name, &v);
    return r == FVM_OK ? fvm_value_to_number(c, &v, &n) : r;
}


/* Assign one computed numeric coordinate through setter/watch dispatch. */
FVM_Result set_number(FVM_Context *c, FVM_Object *o, const char *name, double n)
{
    FVM_Value v = scalar(n);
    return fvm_object_set(c, o, name, &v);
}


/* Read one origin-plus-extent edge using AS2 numeric or string addition. */
FVM_Result edge(FVM_Context *c, FVM_Object *o, unsigned int axis, FVM_Value *out)
{
    FVM_Value origin, extent;
    FVM_Result r = fvm_object_get(c, o, names[axis], &origin);
    if (r == FVM_OK)
    {
        r = fvm_object_get(c, o, names[axis + 2], &extent);
    }
    return r == FVM_OK ? add(c, origin, extent, out) : r;
}


/* Serve the seven derived Rectangle getters; Point results use retained class factories. */
template <unsigned int Property>


/* Read the specialized public property with its original receiver. */
FVM_Result get(FVM_Context *c, FVM_Object *self, unsigned int, const FVM_Value *, FVM_Value *out, void *bindings)
{
    if (Property < 2)
    {
        return fvm_object_get(c, self, names[Property], out);
    }
    if (Property < 4)
    {
        return edge(c, self, Property - 2, out);
    }
    FVM_Value pair[2];
    FVM_Result r;
    if (Property == 5)
    {
        r = edge(c, self, 1, pair + 1);
        if (r == FVM_OK)
        {
            r = edge(c, self, 0, pair);
        }
    }
    else
    {
        r = fields(c, self, names + (Property == 6 ? 2 : 0), 2, pair);
    }
    return r == FVM_OK ? new_point(c, bindings, pair, out) : r;
}


/* Set a scalar side while keeping the opposite side fixed, preserving raw assigned origins. */
FVM_Result side(FVM_Context *c, FVM_Object *self, unsigned int axis, bool leading, const FVM_Value &value)
{
    double origin = 0, target = 0;
    FVM_Result r;
    if (leading)
    {
        FVM_Value extent;
        r = fvm_object_get(c, self, names[axis + 2], &extent);
        if (r == FVM_OK)
        {
            r = number(c, self, names[axis], origin);
        }
        if (r == FVM_OK)
        {
            r = fvm_value_to_number(c, &value, &target);
        }
        FVM_Value changed;
        if (r == FVM_OK)
        {
            r = add(c, extent, scalar(origin - target), &changed);
        }
        if (r == FVM_OK)
        {
            r = fvm_object_set(c, self, names[axis + 2], &changed);
        }
        return r == FVM_OK ? fvm_object_set(c, self, names[axis], &value) : r;
    }
    r = fvm_value_to_number(c, &value, &target);
    if (r == FVM_OK)
    {
        r = number(c, self, names[axis], origin);
    }
    return r == FVM_OK ? set_number(c, self, names[axis + 2], target - origin) : r;
}

/* EN: Read a point coordinate using loaded AVM1 member semantics and host
 * object access. The borrowed point can invoke a getter on the owner thread.
 * RU: Прочитать координату через операции AVM1 в загруженном SWF и через
 * чтение объекта в режиме хоста. Геттер вызывается в потоке владельца. */
FVM_Result coordinate_at(FVM_Context *c, const FVM_Value &point, unsigned int axis, FVM_Value &out)
{
    if (point.type == FVM_VALUE_OBJECT)
    {
        return fvm_object_get(c, point.object, names[axis], &out);
    }
    if (!c->swf_loaded)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Value key;
    fvm_value_string(&key, names[axis]);
    return fvm_exec_member(c, 0, &point, &key, 0, &out);
}


/* Apply derived side, corner or size setters through public field assignment. */
template <unsigned int Property>


/* Write the specialized public property through ordinary field dispatch. */
FVM_Result put(FVM_Context *c, FVM_Object *self, unsigned int argc, const FVM_Value *args, FVM_Value *out, void *)
{
    fvm_value_undefined(out);
    FVM_Value value = argument(argc, args, 0);
    if (Property < 4)
    {
        return side(c, self, Property % 2, Property < 2, value);
    }
    FVM_Result r = FVM_OK;
    for (unsigned int axis = 0; axis < 2; ++axis)
    {
        FVM_Value coordinate;
        if (Property == 4)
        {
            double origin = 0, target = 0;
            FVM_Value extent, changed;
            r = fvm_object_get(c, self, names[axis + 2], &extent);
            if (r == FVM_OK)
            {
                r = number(c, self, names[axis], origin);
            }
            if (r == FVM_OK)
            {
                r = coordinate_at(c, value, axis, coordinate);
            }
            if (r == FVM_OK)
            {
                r = fvm_value_to_number(c, &coordinate, &target);
            }
            if (r == FVM_OK)
            {
                r = add(c, extent, scalar(origin - target), &changed);
            }
            if (r == FVM_OK)
            {
                r = fvm_object_set(c, self, names[axis + 2], &changed);
            }
        }
        else
        {
            r = coordinate_at(c, value, axis, coordinate);
            if (r == FVM_OK)
            {
                r = Property == 5 ? side(c, self, axis, false, coordinate)
                                  : fvm_object_set(c, self, names[axis + 2], &coordinate);
            }
        }
        if (r != FVM_OK)
        {
            return r;
        }
    }
    if (Property == 4)
    {
        for (unsigned int axis = 0; axis < 2; ++axis)
        {
            FVM_Value coordinate;
            r = coordinate_at(c, value, axis, coordinate);
            if (r == FVM_OK)
            {
                r = fvm_object_set(c, self, names[axis], &coordinate);
            }
            if (r != FVM_OK)
            {
                return r;
            }
        }
    }
    return FVM_OK;
}


#include "rectangle_methods.inc"

const char *const properties[] = {"left", "top", "right", "bottom", "topLeft", "bottomRight", "size"};
const FVM_NativeFunction getters[] = {get<0>, get<1>, get<2>, get<3>, get<4>, get<5>, get<6>};
const FVM_NativeFunction setters[] = {put<0>, put<1>, put<2>, put<3>, put<4>, put<5>, put<6>};


/* [GC:] EN: Register enumerable side and Point accessors on the unpublished prototype.
 * The native getter entries retain bindings through graph transfer.
 * RU: Установить перечислимые свойства сторон и точек в неопубликованном прототипе.
 * Геттеры удерживают bindings при передаче графа. */
void stage_properties(FVM_Object *prototype, FVM_Object *bindings)
{
    const size_t registration_order[] = {0, 2, 1, 3, 4, 5, 6}; /* Keep getter IDs stable while registering right before top. */
    for (size_t slot = 0; slot < sizeof(registration_order) / sizeof(registration_order[0]); ++slot)
    {
        const size_t i = registration_order[slot];
        FVM_AccessorEntry accessor;
        accessor.getter = getters[i];
        accessor.setter = setters[i];
        accessor.userdata = bindings;
        accessor.root = bindings;
        prototype->accessors[properties[i]] = accessor;
        prototype->attributes[properties[i]] = FVM_PROPERTY_DONT_DELETE;
    }
}
} // namespace


/* [GC:] Install a Rectangle class/prototype into staged maps before standard publication. */
FVM_Result fvm_rectangle_stage(FVM_Context *c,
                               FVM_Object *geometry,
                               FVM_Object *bindings,
                               FVM_Object *object_proto,
                               FVM_Object *function_proto,
                               fvm_detail::map<fvm_detail::string, FVM_NativeEntry> &constructors)
{


    /* [GC:] Protect unpublished class/prototype edges during allocation and map insertion. */
    FVM_NativeCallGuard guard(c);
    FVM_Object *klass = 0, *prototype = 0;
    /* [GC:] Allocate the constructor identity. */
    FVM_Result r = fvm_object_create(c, &klass);
    if (r == FVM_OK)
    { /* [GC:] Allocate its independent instance prototype. */
        r = fvm_object_create(c, &prototype);
    }
    if (r != FVM_OK)
    {
        return r;
    }
    klass->resource_kind = FVM_GEOMETRY_RECTANGLE_CLASS;
    /* [GC:] Preserve Function inheritance on constructors. */
    klass->prototype = function_proto;
    /* [GC:] Preserve Object inheritance on instances. */
    prototype->prototype = object_proto;
    /* [GC:] Retain the class/prototype cycle for identity and instanceof after graph transport. */
    klass->properties["prototype"] = fvm_geometry_detail::managed(prototype);
    /* [GC:] Retain constructor identity through the instance prototype. */
    prototype->properties["constructor"] = fvm_geometry_detail::managed(klass);
    prototype->attributes["constructor"] = FVM_PROPERTY_BUILTIN_FLAGS;
    FVM_NativeEntry entry;
    entry.callback = constructor;
    /* [GC:] Constructor userdata aliases its traced class root. */
    entry.userdata = klass;
    /* [GC:] Native construction retains the class graph. */
    entry.root = klass;
    klass->constructable = klass->invocable = entry;
    constructors["flash.geom.Rectangle"] = entry;
    /* [GC:] The staged namespace owns the new class. */
    geometry->properties["Rectangle"] = fvm_geometry_detail::managed(klass);
    /* [GC:] Shared Point/Matrix/Rectangle factories retain each other's class identities. */
    bindings->properties["Rectangle"] = fvm_geometry_detail::managed(klass);
    for (size_t i = 0; i < sizeof(methods) / sizeof(methods[0]); ++i)
    {
        if (i == FVM_RECTANGLE_FIRST_METHOD_AFTER_ACCESSORS)
        {
            stage_properties(prototype, bindings);
        }
        entry.callback = methods[i].callback;
        /* [GC:] Factory callbacks share the traced lexical constructor binding graph. */
        entry.userdata = bindings;
        /* [GC:] Keep all factory classes alive after transport and collection. */
        entry.root = bindings;
        prototype->methods[methods[i].name] = entry;
        prototype->attributes[methods[i].name] = FVM_PROPERTY_DONT_DELETE;
    }
    return FVM_OK;
}


/* Validate namespace/class identity without evaluating user accessors. */
bool fvm_rectangle_validate(FVM_Context *c, FVM_Object *geometry)
{
    if (!geometry || geometry->owner != c)
    {
        return false;
    }
    fvm_geometry_detail::Properties::iterator i = geometry->properties.find("Rectangle");
    return i != geometry->properties.end() && i->second.type == FVM_VALUE_OBJECT && i->second.object &&
           i->second.object->owner == c && i->second.object->resource_kind == FVM_GEOMETRY_RECTANGLE_CLASS &&
           i->second.object->constructable.callback == constructor;
}


/* Assign nonoverlapping stable IDs to Rectangle construction, methods and accessors. */
unsigned long fvm_rectangle_callback_id(FVM_NativeFunction callback)
{
    if (callback == constructor)
    {
        return 1200;
    }
    for (size_t i = 0; i < sizeof(methods) / sizeof(methods[0]); ++i)
    {
        if (callback == methods[i].callback)
        {
            return 1210 + (unsigned long)i;
        }
    }
    for (size_t i = 0; i < sizeof(properties) / sizeof(properties[0]); ++i)
    {
        if (callback == getters[i])
        {
            return 1230 + (unsigned long)i;
        }
        if (callback == setters[i])
        {
            return 1240 + (unsigned long)i;
        }
    }
    return 0;
}


/* Restore only known Rectangle callbacks, rejecting unknown transport identifiers. */
FVM_NativeFunction fvm_rectangle_callback_from_id(unsigned long id)
{
    if (id == 1200)
    {
        return constructor;
    }
    if (id >= 1210 && id < 1210 + sizeof(methods) / sizeof(methods[0]))
    {
        return methods[id - 1210].callback;
    }
    if (id >= 1230 && id < 1230 + sizeof(properties) / sizeof(properties[0]))
    {
        return getters[id - 1230];
    }
    if (id >= 1240 && id < 1240 + sizeof(properties) / sizeof(properties[0]))
    {
        return setters[id - 1240];
    }
    return 0;
}
