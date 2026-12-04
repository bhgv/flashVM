/* Copyright (c) 2026 bhgv
 * EN: Encode index-only AVM1 remoting arrays, preserving holes in the wire length.
 * RU: Кодирование массивов AVM1 с одними индексами и пустыми позициями.
 */


    /* [GC:] EN: Write object as a strict array when every enumerable key is a
     * covered index. Borrow object and bound each member through encode(depth).
     * RU: Записать object как строгий массив, если все перечислимые ключи
     * являются индексами в пределах длины. Ограничить encode глубиной depth. */
    bool remoting_array(FVM_Object *object, unsigned int depth)
    {
        require(object->resource_result_valid && object->resource_result.type == FVM_VALUE_NUMBER &&
            object->resource_result.number >= 0 && object->resource_result.number <= FVM_SOL_ARRAY_MAX);
        const unsigned long length = static_cast<unsigned long>(object->resource_result.number);
        FVM_Object *keys = 0;
        const FVM_Result result = fvm_object_enumerate(context_, object, 1, &keys);
        require(result == FVM_OK, result);
        for (fvm_xml::Slots::const_iterator i = keys->indexed.begin(); i != keys->indexed.end(); ++i)
        {
            const FVM_Value &key = i->second;
            unsigned long index = 0;
            if (std::memchr(key.string, 0, fvm_string_size(key)) || !fvm_as_index(key.string, &index) || index >= length)
            {
                return false;
            }
        }

        require(length <= limit_ - bytes_.size(), FVM_UNSUPPORTED);
        integer(STRICT_ARRAY, 1);
        integer(length, 4);
        for (unsigned long i = 0; i < length; ++i)
        {
            char index[3 * sizeof(unsigned long) + 1U];
            std::sprintf(index, "%lu", i);
            FVM_Value value;
            if (!array_value(object, fvm_detail::string(index), value))
            {
                fvm_value_undefined(&value);
            }
            encode(value, depth + 1);
        }
        return true;
    }
