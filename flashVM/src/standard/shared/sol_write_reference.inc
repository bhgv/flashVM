/* Copyright (c) 2026 bhgv
 * EN: Write compound AMF0 values and their object identity references.
 * RU: Запись составных значений AMF0 и ссылок, сохраняющих идентичность объектов.
 */


    /* EN: Assign a first reference, or write a repeated reference and return true.
     * RU: Назначить первую ссылку либо записать повторную и вернуть true. */
    bool reference(FVM_Object *object)
    {
        const unsigned long slot = (unsigned long)object->gc_slot;
        const fvm_detail::map<unsigned long, unsigned long>::const_iterator prior = refs_.find(slot);
        if (prior != refs_.end())
        {
            integer(REFERENCE, 1);
            integer(prior->second, 2);
            return true;
        }
        const size_t index = refs_.size() + reserved_refs_;
        require(index < FVM_SOL_MAX_REFERENCES, FVM_UNSUPPORTED);
        refs_[slot] = (unsigned long)index;
        return false;
    }


    /* [GC:] EN: Emit one complex value or its already assigned AMF0 reference.
     * RU: Записать сложное значение или присвоенную ему ссылку AMF0. */
    void complex(FVM_Object *object, Marker marker, unsigned int depth, const fvm_detail::string *alias = 0)
    {
        if (reference(object))
        {
            return;
        }
        if (marker == ARRAY && remoting_ && remoting_array(object, depth))
        {
            return;
        }
        integer(marker, 1);
        if (alias)
        {
            text(alias->data(), alias->size(), 2);
        }
        if (marker == ARRAY)
        {
            require(object->resource_result_valid && object->resource_result.type == FVM_VALUE_NUMBER &&
                object->resource_result.number >= 0 && object->resource_result.number <= FVM_SOL_ARRAY_MAX);
            integer((unsigned long)object->resource_result.number, 4);
        }
        if (marker == ARRAY && (message_ || remoting_))
        {
            array_fields(object, depth + 1);
        }
        else
        {
            properties(object, depth + 1, false);
        }
        integer(0, 2);
        integer(OBJECT_END, 1);
    }
