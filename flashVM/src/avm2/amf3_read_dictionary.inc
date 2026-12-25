/* Copyright (c) 2026 bhgv
 * [GC:] EN: Decode AMF3 dictionaries into the same managed pairs used by AS3.
 * RU: Читать Dictionary AMF3 в те же управляемые пары, которыми пользуется AS3.
 */


    /* [GC:] EN: Read a reference or a fresh Dictionary at depth. The AMF
     * tables keep every key and value live, including weak keys, until return.
     * RU: Прочитать ссылку или новый Dictionary на глубине depth. Таблицы AMF
     * удерживают все ключи и значения, включая слабые ключи, до возврата. */
    FVM_Value dictionary(unsigned int depth)
    {
        require(script_ && script_->movie.swf_version >= FVM_SWF_VERSION_10, FVM_UNSUPPORTED);
        const unsigned long header = u29();
        const size_t count = header >> FVM_AMF3_REF_SHIFT;
        if (!(header & FVM_AMF3_INLINE))
        {
            const FVM_Value prior = reference(count, FVM_RESOURCE_AVM2_LIBRARY_VALUE);
            require(dictionary_value(context_, prior));
            return prior;
        }
        const unsigned int weak = *take(1);
        require(weak == FVM_AMF3_DICTIONARY_STRONG || weak == FVM_AMF3_DICTIONARY_WEAK);
        require(count <= FVM_AVM2_DICTIONARY_ENTRY_LIMIT, FVM_UNSUPPORTED);
        require(count <= (size_ - at_) / 2, FVM_NOT_FOUND);
        typedef fvm_detail::map<unsigned long, FVM_Value>::entry Slot;
        reserve(sizeof(FVM_Object) + sizeof(FVM_Value) + 2 * sizeof(Slot));
        const size_t pair = sizeof(FVM_Object) + 3 * sizeof(Slot) + (weak ? sizeof(FVM_WeakObjectRef) : 0);
        require(count <= limit_ / pair, FVM_OUT_OF_MEMORY);
        reserve(count * pair);
        const FVM_Result charged = charge_byte_array(work_, count * pair);
        require(charged == FVM_OK, charged);
        FVM_Value out;
        const FVM_Result created = new_library_value(context_, NativeDictionary, out);
        require(created == FVM_OK, created);
        objects_.push_back(out);
        fvm_value_boolean(&out.object->indexed[LibraryFirst], weak == FVM_AMF3_DICTIONARY_WEAK);
        AmfDictionaryKeys keys;
        for (size_t i = 0; i < count; ++i)
        {
            const FVM_Value key = value(depth + 1);
            const FVM_Result unique = keys.record(key, work_, limit_);
            require(unique == FVM_OK, unique);
            const FVM_Value item = value(depth + 1);
            if (!snapshot_.data.empty())
            {
                /* [GC:] EN: readExternal may have edited the partially decoded
                 * dictionary via a reference. Charge and verify the live lookup.
                 * RU: readExternal может изменить словарь по ссылке до завершения
                 * чтения. Учесть повторный поиск в текущих парах и проверить его. */
                for (size_t j = 0; j < out.object->indexed.size(); ++j)
                {
                    const FVM_Result step = work_.step();
                    require(step == FVM_OK, step);
                }
                FVM_Value previous;
                bool present = false;
                const FVM_Result status = dictionary_read(*out.object, key, previous, present);
                require(status == FVM_OK, status);
                require(!present);
            }
            const FVM_Result stored = dictionary_append(*out.object, i, key, item);
            require(stored == FVM_OK, stored);
        }
        return out;
    }
