/* Copyright (c) 2026 bhgv
 * EN: Execute the document class on the native root clip using rooted lexical scopes.
 * RU: Выполнить класс документа на нативном корне с удерживаемыми лексическими областями.
 */
#include "activation.hpp"
#include "host_bindings.hpp"

namespace fvm_avm2
{


/* EN/RU: See activation.hpp. / См. activation.hpp. */
const DocumentClass *Script::document() const
{
    const DocumentClass &link = movie.document_class;
    return link.entry < movie.entries.size() && &movie.entries[link.entry] == &entry_ ? &link : 0;
}


/* EN/RU: See activation.hpp. / См. activation.hpp. */
bool Script::is_root(const FVM_Value &receiver) const
{
    return document() && receiver.type == FVM_VALUE_OBJECT && receiver.object == context->swf_root;
}


/* EN/RU: See activation.hpp. / См. activation.hpp. */
bool Script::scope_receiver(const FVM_Value &receiver) const
{
    if (receiver.type != FVM_VALUE_OBJECT)
    {
        return false;
    }
    if (owns(receiver) || is_root(receiver) ||
        (!class_scope_.empty() && receiver.object == class_scope_.back().object))
    {
        return true;
    }
    for (size_t i = 0; i < display_.size(); ++i)
    {
        if (display_[i].type == FVM_VALUE_OBJECT && receiver.object == display_[i].object)
        {
            return true;
        }
    }
    return false;
}


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Script::read_class(GlobalNative id, FVM_Value &out)
{
    if (id < NativeObject || id > NativeMovieClip)
    {
        return native_class(context, id, out);
    }
    if (display_.empty())
    {
        return FVM_UNSUPPORTED;
    }
    FVM_Value &value = display_[id - NativeObject];
    if (value.type != FVM_VALUE_OBJECT)
    {
        FVM_Object *object = 0;
        const FVM_Result result = fvm_object_create(context, &object);
        if (result != FVM_OK)
        {
            return result;
        }
        value.type = FVM_VALUE_OBJECT;
        value.object = object;
    }
    out = value;
    return FVM_OK;
}


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Script::new_class(const FVM_Value &base, const FVM_Value *outer, size_t outer_count,
                            const fvm_detail::vector<FVM_Value> &local, size_t available, unsigned int depth,
                            FVM_Value &out)
{
    const DocumentClass *link = document();
    if (!link || !class_scope_.empty() || base.type != FVM_VALUE_OBJECT ||
        base.object != display_[link->base - NativeObject].object)
    {
        return FVM_ERROR;
    }
    const size_t captured = outer_count + local.size();
    if (captured != movie.methods[link->static_init].outer ||
        captured + 1 != movie.methods[link->instance_init].outer)
    {
        return FVM_INVALID_ARGUMENT;
    }
    class_scope_.resize(captured + 1);
    for (size_t i = 0; i < outer_count; ++i)
    {
        class_scope_[i] = outer[i];
    }
    for (size_t i = 0; i < local.size(); ++i)
    {
        class_scope_[outer_count + i] = local[i];
    }
    FVM_Object *object = 0;
    const FVM_Result result = fvm_object_create(context, &object);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_Value &klass = class_scope_.back();
    klass.type = FVM_VALUE_OBJECT;
    klass.object = object;
    FVM_Value ignored;
    const FVM_Result initialized = Activation::invoke(*this, link->static_init, klass, 0, 0, available, depth,
                                                      ignored, class_scope_.begin());
    if (initialized == FVM_OK)
    {
        out = klass;
    }
    return initialized;
}


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Script::construct_super(const FVM_Value &receiver)
{
    if (!is_root(receiver) || base_constructed_)
    {
        return FVM_ERROR;
    }
    /* EN: The timeline importer already allocated and initialized the native display object.
     * RU: Импортёр таймлайна уже выделил и инициализировал нативный объект сцены. */
    base_constructed_ = true;
    return FVM_OK;
}


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Script::run_document(const DocumentClass &link, size_t available)
{
    if (class_scope_.empty() || get(link.slot).type != FVM_VALUE_OBJECT ||
        get(link.slot).object != class_scope_.back().object)
    {
        return FVM_ERROR;
    }
    FVM_Value receiver, ignored;
    fvm_value_undefined(&receiver);
    receiver.type = FVM_VALUE_OBJECT;
    receiver.object = context->swf_root;
    const FVM_Result result = Activation::invoke(*this, link.instance_init, receiver, 0, 0, available, 0,
                                                 ignored, class_scope_.begin());
    return result == FVM_OK && !base_constructed_ ? FVM_ERROR : result;
}


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::class_operation(const Instruction &ins)
{
    if (ins.opcode == ConstructSuper)
    {
        const FVM_Result result = script_.construct_super(stack_.back());
        stack_.pop_back();
        return result;
    }
    FVM_Value klass;
    const FVM_Result result = script_.new_class(stack_.back(), outer_, method_.outer, scopes_,
                                               available_, depth_ + 1, klass);
    if (result == FVM_OK)
    {
        stack_.back() = klass;
    }
    return result;
}
}
