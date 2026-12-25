/* Copyright (c) 2026 bhgv
 * [GC:] EN: Read packed numeric and recursive object Vectors inside Reader.
 * RU: Читать числовые и рекурсивные объектные Vector в классе Reader.
 */


    /* EN: Resolve an inline Vector marker, consuming the shared type-name string
     * only for object Vectors. Reject unimplemented class aliases.
     * RU: Определить тип по маркеру Vector и прочитать строку имени типа только
     * для объектов. Отклонить неподдерживаемые псевдонимы классов. */
    Type vector_element_class(unsigned int marker)
    {
        switch (marker)
        {
        case FVM_AMF3_VECTOR_INT:
            return VectorIntType;
        case FVM_AMF3_VECTOR_UINT:
            return VectorUIntType;
        case FVM_AMF3_VECTOR_NUMBER:
            return VectorNumberType;
        default:
        {
            const FVM_Value name = string();
            const size_t size = fvm_string_size(name);
            if (!size)
            {
                return VectorObjectType;
            }
            require(size == 1 && name.string[0] == '*', FVM_UNSUPPORTED);
            return VectorAnyType;
        }
        }
    }


    /* [GC:] EN: Decode the payload following marker at the given nesting depth.
     * Root the initialized Vector before reading recursive children. Validate the
     * byte range, storage and work limits before allocating any element slots.
     * RU: Прочитать данные после marker на глубине depth. Удерживать созданный
     * Vector до чтения вложенных значений. До выделения ячеек проверить длину
     * входных данных, доступную память и бюджет исполнения. */
    FVM_Value vector_data(unsigned int marker, unsigned int depth)
    {
        require(vector_amf_enabled(script_), FVM_UNSUPPORTED);
        const unsigned long header = u29();
        const size_t count = header >> FVM_AMF3_REF_SHIFT;
        if (!(header & FVM_AMF3_INLINE))
        {
            const FVM_Value prior = reference(count, FVM_RESOURCE_AVM2_VECTOR);
            const VectorValue *target = vector_value(context_, prior);
            require(target && vector_amf_marker(target->type) == marker);
            return prior;
        }
        const unsigned int fixed = *take(1);
        require(fixed == FVM_AMF3_VECTOR_VARIABLE || fixed == FVM_AMF3_VECTOR_FIXED);
        const Type type = vector_element_class(marker);
        const size_t width = marker == FVM_AMF3_VECTOR_OBJECT ? 1 :
            type == VectorNumberType ? sizeof(uint64_t) : sizeof(uint32_t);
        require(count <= (size_ - at_) / width, FVM_NOT_FOUND);
        reserve(sizeof(FVM_Object) + sizeof(VectorValue) + sizeof(FVM_Value));
        require(count <= limit_ / sizeof(FVM_Value) &&
            count <= byte_array_limit(*script_) / sizeof(FVM_Value), FVM_OUT_OF_MEMORY);
        reserve(count * sizeof(FVM_Value));
        const FVM_Result charged = charge_byte_array(work_, count * sizeof(FVM_Value));
        require(charged == FVM_OK, charged);
        FVM_Value out;
        const FVM_Result allocated = new_vector(context_, type, count, fixed == FVM_AMF3_VECTOR_FIXED, out);
        require(allocated == FVM_OK, allocated);
        objects_.push_back(out);
        VectorValue &vector = *vector_value(context_, out);
        for (size_t i = 0; i < count; ++i)
        {
            if (marker == FVM_AMF3_VECTOR_OBJECT)
            {
                FVM_Value child = value(depth + 1);
                const FVM_Result converted = coerce(context_, child, vector_element_type(type));
                require(converted == FVM_OK, converted);
                /* A nested readExternal can reach and resize this Vector by reference. */
                require(vector.elements.size() == count);
                vector.elements[i] = child;
            }
            else if (type == VectorNumberType)
            {
                fvm_value_number(&vector.elements[i], real());
            }
            else
            {
                const unsigned long bits = static_cast<unsigned long>(read_byte_word(take(width), width, false));
                fvm_value_number(&vector.elements[i], type == VectorIntType ? fvm_numeric_signed_word(bits) : bits);
            }
        }
        return out;
    }
