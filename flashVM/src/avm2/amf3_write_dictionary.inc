/* Copyright (c) 2026 bhgv
 * [GC:] EN: Snapshot live Dictionary pairs before nested AMF3 writes.
 * RU: Сохранить живые пары Dictionary до вложенных записей AMF3.
 */


    /* EN: Convert a supported signed integer key to its AMF3 decimal String.
     * The snapshot owns the converted text through the context string pool.
     * RU: Представить знаковый целочисленный ключ десятичной строкой AMF3.
     * Снимок удерживает полученный текст через пул строк контекста. */
    void dictionary_number(FVM_Value &key)
    {
        const double n = key.number;
        require(n >= FVM_INT32_MIN_NUMBER && n <= FVM_INT32_MAX_NUMBER && n == std::floor(n), FVM_UNSUPPORTED);
        char name[3 * sizeof(long) + 2];
        const int length = std::sprintf(name, "%ld", static_cast<long>(n));
        require(length > 0);
        reserve(static_cast<size_t>(length) + 1);
        const FVM_Result result = fvm_value_string_bytes(&key, name, static_cast<size_t>(length));
        const FVM_Result owned = fvm_native_result(context_, result, &key);
        require(owned == FVM_OK, owned);
    }


    /* [GC:] EN: Count only live pairs on the first pass. On the second pass,
     * retain their fields in items and reject ambiguous wire names. No guest
     * code runs while iterating the borrowed table.
     * RU: Сначала сосчитать только живые пары. При втором проходе сохранить
     * поля в items и отклонить совпадающие имена. Во время обхода заимствованной
     * таблицы гостевой код не выполняется. */
    size_t dictionary_pairs(const Slots &table, fvm_detail::vector<FVM_Value> *items)
    {
        AmfDictionaryKeys keys;
        size_t count = 0;
        for (Slots::const_iterator it = table.begin(); it != table.end(); ++it)
        {
            const FVM_Result step = work_.step();
            require(step == FVM_OK, step);
            FVM_Value key, child;
            if (it->first < LibrarySecond || !dictionary_pair(it->second, key, child))
            {
                continue;
            }
            ++count;
            if (items)
            {
                if (key.type == FVM_VALUE_NUMBER)
                {
                    dictionary_number(key);
                }
                const FVM_Result unique = keys.record(key, work_, limit_);
                require(unique == FVM_OK, unique == FVM_INVALID_ARGUMENT ? FVM_UNSUPPORTED : unique);
                items->push_back(key);
                items->push_back(child);
            }
        }
        return count;
    }


    /* [GC:] EN: Emit one Dictionary or its reference at depth. Root the
     * snapshot across callbacks that can delete entries or collect weak keys.
     * RU: Записать Dictionary либо ссылку на глубине depth. Удерживать снимок
     * при вызовах, способных удалить записи или освободить слабые ключи. */
    void dictionary(const FVM_Value &item, unsigned int depth)
    {
        require(script_ && script_->movie.swf_version >= FVM_SWF_VERSION_10, FVM_UNSUPPORTED);
        *append(1) = FVM_AMF3_DICTIONARY;
        if (reference(item))
        {
            return;
        }
        const Slots &table = item.object->indexed;
        const Slots::const_iterator flag = table.find(LibraryFirst);
        require(flag != table.end() && flag->second.type == FVM_VALUE_BOOLEAN);
        const size_t count = dictionary_pairs(table, 0);
        require(count <= FVM_AVM2_DICTIONARY_ENTRY_LIMIT, FVM_UNSUPPORTED);
        require(count <= limit_ / (2 * sizeof(FVM_Value)), FVM_OUT_OF_MEMORY);
        reserve(count * 2 * sizeof(FVM_Value));
        fvm_detail::vector<FVM_Value> items;
        FVM_ValueVectorRootScope roots(context_, items);
        items.reserve(count * 2);
        require(dictionary_pairs(table, &items) == count);
        inline_header(count);
        *append(1) = flag->second.boolean ? FVM_AMF3_DICTIONARY_WEAK : FVM_AMF3_DICTIONARY_STRONG;
        for (size_t i = 0; i < items.size(); ++i)
        {
            value(items[i], depth + 1);
        }
    }
