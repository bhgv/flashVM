/* Copyright (c) 2026 bhgv
 * EN: Read and write verified positional slots from the current activation.
 * RU: Читать и записывать проверенные позиционные слоты из текущей активации.
 */


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::fixed_slot(const Instruction &ins)
{
    FVM_GCBackground &gc = script_.context->gc_background;
    const bool read = ins.opcode == GetSlot || ins.opcode == GetGlobalSlot;
    const bool explicit_receiver = ins.opcode == GetSlot || ins.opcode == SetSlot;
    const size_t used = static_cast<size_t>(explicit_receiver) + static_cast<size_t>(!read);
    const size_t first = stack_.size() - used;
    FVM_Value value;
    fvm_value_undefined(&value);
    FVM_Result result = FVM_OK;
    const size_t klass = explicit_receiver ? class_index(script_.movie, stack_[first]) : FVM_AVM2_NO_CLASS;
    const Instance target = explicit_receiver && klass == FVM_AVM2_NO_CLASS ?
        instance(script_.movie, stack_[first]) : Instance();
    if (target.storage || klass != FVM_AVM2_NO_CLASS)
    {
        const unsigned long id = static_cast<unsigned long>(ins.index);
        size_t slot = FVM_AVM2_NO_SLOT;
        if (klass != FVM_AVM2_NO_CLASS)
        {
            slot = static_slot(script_.movie, klass, method_.lexical_class, id);
        }
        else
        {
            slot = typed_instance_slot(script_.movie, target.index, method_.lexical_class, id);
        }
        if (slot == FVM_AVM2_NO_SLOT && target.storage)
        {
            gc.frame = 0;
            const ForeignSlot inherited = foreign_instance_slot(script_.movie, target.index, id);
            if (!inherited.movie)
            {
                return FVM_ERROR;
            }
            const Instance base = instance(*inherited.movie, stack_[first]);
            if (!base.storage)
            {
                return FVM_ERROR;
            }
            if (read)
            {
                result = read_field(*inherited.movie, base.storage, inherited.index, value);
            }
            else
            {
                FVM_Object *root = 0;
                result = fvm_movieclip_storage::private_object(inherited.movie->library, "root", root);
                if (result == FVM_OK)
                {
                    Script declaring(script_.context, *inherited.movie, inherited.movie->classes[base.index].entry,
                                     root, script_.work);
                    result = set_field(declaring, base.storage, inherited.index, stack_.back(), false);
                }
            }
        }
        else if (slot == FVM_AVM2_NO_SLOT)
        {
            return FVM_ERROR;
        }
        else
        {
            FVM_Object *storage = target.storage ? target.storage : stack_[first].object;
            if (gc.frame)
            {
                const FVM_Value *current = stored_field(storage, slot);
                const Slot &field = script_.movie.fields[slot].slot;
                if (!target.storage || !current || fvm_table_index_binding(*current) ||
                    (!read && (field.constant || field.type != AnyType)))
                {
                    gc.frame = 0;
                }
                else if (!read)
                {
                    fvm_gc_background_store(script_.context, stack_.back());
                }
            }
            result = read ? read_field(script_.movie, storage, slot, value) :
                set_field(script_, storage, slot, stack_.back(), false);
        }
    }
    else if (explicit_receiver && activation_scope(script_.movie, stack_[first]))
    {
        gc.frame = 0;
        FVM_Object *scope = stack_[first].object;
        size_t slot;
        result = activation_slot(script_, scope, ins.index, 0, slot);
        if (result == FVM_OK)
        {
            if (read)
            {
                result = read_capture(script_.movie, scope, slot, value);
            }
            else
            {
                const size_t layout = static_cast<size_t>(&method_ - script_.movie.methods.begin());
                const CaptureWrite mode = capture_layout(scope) == layout ? WriteOwnCaptureSlot : AssignCapture;
                result = write_capture(script_, scope, slot, stack_.back(), mode);
            }
        }
    }
    else
    {
        gc.frame = 0;
        const size_t slot = explicit_receiver ? ins.arguments : ins.index;
        if (explicit_receiver && (slot == FVM_AVM2_NO_SLOT || !script_.owns(stack_[first])))
        {
            return FVM_ERROR;
        }
        if (read)
        {
            result = script_.get(slot, value);
        }
        else
        {
            result = script_.set(slot, stack_.back(), false);
        }
    }
    if (result == FVM_OK)
    {
        stack_.resize(first);
        if (read)
        {
            stack_.push_back(value);
        }
    }
    return result;
}
