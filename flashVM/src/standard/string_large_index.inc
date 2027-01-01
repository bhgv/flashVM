/* Copyright (c) 2027 bhgv
 * EN: Borrow large immutable ASCII strings directly for indexed operations.
 * RU: Заимствовать большие неизменяемые строки ASCII для индексных операций.
 */


/* EN: Select the original bytes only for large ASCII String receivers with
 * primitive arguments. Otherwise keep the normal UTF-16 view and snapshot
 * semantics, including object coercion callbacks and surrogate pairs.
 * RU: Выбирать исходные байты лишь для больших ASCII-строк с примитивными
 * аргументами. Иначе сохранять вид UTF-16 и снимки при обратных вызовах. */
class IndexedText
{
    const Units *units_; /* Ordinary cached or private UTF-16 view. / Обычный вид UTF-16. */
    FVM_Value source_;   /* Borrowed immutable ASCII source. / Заимствованные байты ASCII. */
    size_t size_;        /* Exact ASCII byte and unit count. / Длина ASCII в байтах и единицах. */
    bool ascii_;         /* True when offsets are byte offsets. / Индексы совпадают с байтами. */

  public:


    /* EN: Prepare an empty view; read binds it to caller-owned storage.
     * RU: Подготовить пустой вид; read связывает его с памятью вызывающего. */
    IndexedText() : units_(0), size_(0), ascii_(false)
    {
        fvm_value_undefined(&source_);
    }


    /* EN: Snapshot used arguments only when they may invoke guest code.
     * Return a borrowed byte view only if every byte is one UTF-16 unit.
     * RU: Брать снимок, когда аргументы могут вызвать гостевой код.
     * Заимствовать байты, только если каждый байт — одна единица UTF-16. */
    FVM_Result read(FVM_Context *c, FVM_Object *self, unsigned count,
                    const FVM_Value *args, unsigned used, Units &storage)
    {
        units_ = &storage;
        if (self->resource_kind == STRING_OBJECT)
        {
            const unsigned limit = count < used ? count : used;
            unsigned i = 0;
            while (i < limit && args[i].type != FVM_VALUE_OBJECT)
            {
                ++i;
            }
            if (i == limit)
            {
                FVM_Result result = value(c,self,0,0,&source_,0);
                if (result != FVM_OK)
                {
                    return result;
                }
                size_ = fvm_string_size(source_);
                if (size_ > FVM_STRING_READ_MAX_BYTES)
                {
                    size_t units = 0;
                    /* EN: For validated WTF-8, byte count equals UTF-16
                     * count exactly for ASCII. Reuse the owner's cached
                     * metadata, not a rescan or a decoded buffer.
                     * RU: Для проверенного WTF-8 длины равны лишь у ASCII.
                     * Использовать метаданные владельца без новой копии. */
                    result = fvm_context_string_length(c,source_,size_,units);
                    if (result != FVM_OK)
                    {
                        return result;
                    }
                    if (units == size_)
                    {
                        ascii_ = true;
                        return FVM_OK;
                    }
                }
            }
        }
        return indexed_receiver(c,self,count,args,used,storage,units_);
    }


    /* EN/RU: Exact UTF-16 unit count. / Число единиц UTF-16. */
    size_t size() const
    {
        return ascii_ ? size_ : units_->size();
    }


    /* EN/RU: Access an in-range UTF-16 unit. / Получить единицу UTF-16. */
    unsigned int operator[](size_t i) const
    {
        return ascii_ ? static_cast<unsigned char>(source_.string[i]) : (*units_)[i];
    }


    /* EN: Publish a counted slice, retaining the exact per-unit work charge
     * and cancellation. No temporary decoded or re-encoded ASCII buffer.
     * RU: Выдать срез, сохраняя точный учёт единиц работы и отмену.
     * Для ASCII не создавать декодированный и повторно кодированный буфер. */
    FVM_Result slice(FVM_Context *c,size_t first,size_t end,FVM_Value *out,FVM_ExecutionWorkScope &work) const
    {
        if (!ascii_)
        {
            return encode(c,*units_,first,end,out,&work);
        }
        FVM_Result result = work.step(end-first);
        if (result != FVM_OK)
        {
            return result;
        }
        FVM_Value range;
        result = fvm_value_string_bytes(&range,source_.string+first,end-first);
        return result == FVM_OK ? fvm_value_to_string(c,&range,out) : result;
    }
};
