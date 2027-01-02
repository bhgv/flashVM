/* Copyright (c) 2027 bhgv
 * [GC:] EN: Own the tracked AVM2 activation register, operand, scope and cursor roots.
 * RU: Владеть учтёнными корнями регистров, операндов, областей и курсоров AVM2.
 */

/* EN/RU: See activation.hpp. / См. activation.hpp. */
Activation::Activation(Script &script, Method &method, const FVM_Value *outer, size_t outer_count,
                       size_t available, unsigned int depth)
    : script_(script), method_(method), outer_(outer), outer_count_(outer_count), available_(available), depth_(depth), initial_receiver_(0),
      local_roots_(script.context, locals_.values()), operand_roots_(script.context, stack_.values()),
      scope_roots_(script.context, scopes_.values()), enum_roots_(script.context, enumeration_roots_.values())
{
    unsigned long *const debt = &script.context->gc_background.loss_debt;
    locals_.track_losses(debt, script.context);
    stack_.track_losses(debt, script.context);
    scopes_.track_losses(debt, script.context);
    enumeration_roots_.track_losses(debt, script.context);
    locals_.resize(method.locals);
    stack_.reserve(method.stack);
    scopes_.reserve(method.scopes);
}


/* [GC:] EN/RU: See activation.hpp. / См. activation.hpp. */
Activation::~Activation()
{
    locals_.release_roots();
    stack_.release_roots();
    scopes_.release_roots();
    enumeration_roots_.release_roots();
}


/* [GC:] EN/RU: See activation.hpp. / См. activation.hpp. */
void Activation::store_local(size_t index, const FVM_Value &value)
{
    locals_.set(index, value);
}
