/* Copyright (c) 2026 bhgv
 * [GC:] EN: Write typed Vector values using the enclosing Writer reference tables.
 * RU: Записывать типизированные Vector с таблицами ссылок текущего Writer.
 */


    /* [GC:] EN: Emit the marker and identity of item, followed by its borrowed
     * Vector storage when inline. Snapshot reference elements before descending
     * from depth into callbacks that can resize or clear the source.
     * RU: Записать маркер и ссылку item либо данные заимствованного Vector.
     * Сохранить ссылочные элементы до перехода с глубины depth к вложенным
     * вызовам, способным изменить размер или очистить исходные данные. */
    void vector_data(const FVM_Value &item, const VectorValue &vector, unsigned int depth)
    {
        require(vector_amf_enabled(script_), FVM_UNSUPPORTED);
        const unsigned char marker = vector_amf_marker(vector.type);
        require(marker != 0, FVM_UNSUPPORTED);
        *append(1) = marker;
        if (reference(item))
        {
            return;
        }
        const size_t count = vector.elements.size();
        inline_header(count);
        *append(1) = vector.fixed ? FVM_AMF3_VECTOR_FIXED : FVM_AMF3_VECTOR_VARIABLE;
        if (marker == FVM_AMF3_VECTOR_OBJECT)
        {
            if (vector.type == VectorAnyType)
            {
                string("*", 1);
            }
            else
            {
                inline_header(0); /* Object has no registered alias. */
            }
            require(count <= limit_ / sizeof(FVM_Value), FVM_OUT_OF_MEMORY);
            reserve(count * sizeof(FVM_Value));
            const FVM_Result charged = charge_byte_array(work_, count * sizeof(FVM_Value));
            require(charged == FVM_OK, charged);
            fvm_detail::vector<FVM_Value> items;
            FVM_ValueVectorRootScope roots(context_, items);
            items.reserve(count);
            for (size_t i = 0; i < count; ++i)
            {
                items.push_back(vector.elements[i]);
            }
            for (size_t i = 0; i < count; ++i)
            {
                value(items[i], depth + 1);
            }
            return;
        }
        const size_t width = marker == FVM_AMF3_VECTOR_NUMBER ? sizeof(uint64_t) : sizeof(uint32_t);
        require(count <= capacity_ / width, FVM_OUT_OF_MEMORY);
        unsigned char *packed = append(count * width);
        for (size_t i = 0; i < count; ++i)
        {
            const FVM_Value &element = vector.elements[i];
            require(element.type == FVM_VALUE_NUMBER);
            uint64_t bits;
            if (marker == FVM_AMF3_VECTOR_NUMBER)
            {
                std::memcpy(&bits, &element.number, sizeof(bits));
            }
            else
            {
                bits = fvm_numeric_word(element.number);
            }
            write_byte_word(packed + i * width, width, false, bits);
        }
    }
