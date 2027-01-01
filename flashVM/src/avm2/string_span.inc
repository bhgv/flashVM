/* Copyright (c) 2027 bhgv
 * EN: Read validated immutable WTF-8 in either direction at AS3 UTF-16 indices.
 * RU: Доступ в обоих направлениях к проверенному неизменяемому WTF-8 по индексам UTF-16 AS3.
 */


/* [GC:] EN: The caller roots the immutable receiver. The cursor holds no
 * decoded array and may only be used before guest code can change ownership.
 * RU: Вызывающий удерживает неизменяемую строку. Курсор не создаёт массива
 * и используется только до возможной передачи управления гостевому коду. */
class StringSpan
{
    const char *data_;       /* Borrowed, counted WTF-8 / заимствованные байты. */
    size_t bytes_;           /* Original byte count / размер исходной строки. */
    size_t size_;            /* AS3 unit count / число единиц AS3. */
    mutable size_t byte_;    /* Start of current scalar / начало текущего символа. */
    mutable size_t after_;   /* First byte after scalar / байт за символом. */
    mutable size_t unit_;    /* Index of its first unit / индекс первой единицы. */
    mutable unsigned long code_; /* Scalar or lone surrogate / код или одиночный суррогат. */


    /* EN: Decode the verified scalar starting at byte_. Never called for empty spans.
     * RU: Прочитать проверенный код с позиции byte_. Не вызывается на пустых данных. */
    void decode() const
    {
        after_ = byte_;
        fvm_string_read(data_, bytes_, after_, code_);
    }


    /* EN: Move to the preceding scalar, starting from a known character boundary.
     * RU: Перейти к предшествующему символу с известной границы. */
    void previous() const
    {
        do
        {
            --byte_;
        } while (byte_ && (static_cast<unsigned char>(data_[byte_]) & FVM_UTF8_CONTINUATION_CLASS_MASK)
                          == FVM_UTF8_CONTINUATION_MARKER);
        decode();
        unit_ -= code_ >= FVM_UTF16_SUPPLEMENTARY_OFFSET ? 2 : 1;
    }

  public:


    /* EN: Start a read-only view over value with the validated length units.
     * RU: Создать представление value с проверенной длиной units. */
    StringSpan(const FVM_Value &value, size_t units)
        : data_(value.string), bytes_(fvm_string_size(value)), size_(units), byte_(0), after_(0), unit_(0), code_(0)
    {
    }


    /* EN/RU: AS3 length in UTF-16 units / длина AS3 в единицах UTF-16. */
    size_t size() const
    {
        return size_;
    }


    /* EN/RU: True if unit offsets are byte offsets / совпадают ли индексы с байтами. */
    bool ascii() const
    {
        return bytes_ == size_;
    }


    /* EN/RU: Borrow bytes until return to the VM / заимствовать байты до возврата в ВМ. */
    const char *data() const
    {
        return data_;
    }


    /* EN: Fetch an in-range unit. Start near the closer end on first use,
     * then follow the previous position for searches in either direction.
     * RU: Получить единицу по допустимому индексу. Начать с ближнего края,
     * затем использовать предыдущее положение для поиска в любом направлении. */
    unsigned int operator[](size_t index) const
    {
        if (ascii())
        {
            return static_cast<unsigned char>(data_[index]);
        }
        if (!after_)
        {
            if (index > size_ / 2)
            {
                byte_ = bytes_;
                unit_ = size_;
                previous();
            }
            else
            {
                decode();
            }
        }
        while (index < unit_)
        {
            previous();
        }
        while (index - unit_ >= (code_ >= FVM_UTF16_SUPPLEMENTARY_OFFSET ? 2U : 1U))
        {
            unit_ += code_ >= FVM_UTF16_SUPPLEMENTARY_OFFSET ? 2 : 1;
            byte_ = after_;
            decode();
        }
        if (code_ < FVM_UTF16_SUPPLEMENTARY_OFFSET)
        {
            return static_cast<unsigned int>(code_);
        }
        const unsigned long payload = code_ - FVM_UTF16_SUPPLEMENTARY_OFFSET;
        return static_cast<unsigned int>(unit_ == index ?
            FVM_UTF16_HIGH_SURROGATE_BASE + (payload >> FVM_UTF16_PAIR_PAYLOAD_BITS) :
            FVM_UTF16_LOW_SURROGATE_BASE + (payload & FVM_UTF16_PAIR_PAYLOAD_MASK));
    }
};


/* [GC:] EN: Copy only the requested units. Direct ASCII slices can use
 * the context's ordinary snapshot API. A split pair returns a lone surrogate.
 * RU: Копировать только запрошенные единицы. Для ASCII использовать службу
 * копирования контекста. При разделении пары вернуть одиночный суррогат. */
FVM_Result encode_text(Script &script, const StringSpan &text, size_t begin, size_t end, FVM_Value &out)
{
    if (!text.ascii())
    {
        return encode_units(script, text, begin, end, out);
    }
    const FVM_Result status = script.work.step(end - begin);
    if (status != FVM_OK)
    {
        return status;
    }
    FVM_Value borrowed;
    fvm_value_undefined(&borrowed);
    borrowed.type = FVM_VALUE_STRING;
    borrowed.string = text.data() + begin;
    borrowed.string_size = end - begin;
    return fvm_value_to_string(script.context, &borrowed, &out);
}
