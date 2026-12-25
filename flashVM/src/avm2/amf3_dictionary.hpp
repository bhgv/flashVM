/* Copyright (c) 2026 bhgv
 * [GC:] EN: Track distinct AMF3 Dictionary keys inside a rooted codec operation.
 * RU: Учитывать различные ключи Dictionary внутри удерживаемой операции AMF3.
 */
#ifndef FVM_AVM2_AMF3_DICTIONARY_HPP
#define FVM_AVM2_AMF3_DICTIONARY_HPP
#include "byte_array.hpp"
#include "library_dictionary.hpp"
#include "library_values.hpp"
#include "script.hpp"
#include "../gc/common/weak_object.hpp"
#include "../swf/format_constants.h"

namespace fvm_avm2
{


/* [GC:] EN: Keys use counted text or the address of a rooted, nonmoving object.
 * The collector can renumber heap slots during an externalizable callback.
 * RU: Ключи представлены строками с длиной либо адресами удерживаемых объектов.
 * При вызове внешнего сериализатора сборщик может перенумеровать ячейки кучи. */
class AmfDictionaryKeys
{
    typedef fvm_detail::map<fvm_detail::string, bool> Names; /* EN: Unique text, including embedded NUL. / RU: Уникальный текст, включая встроенные NUL. */
    typedef fvm_detail::map<uintptr_t, bool> Objects;         /* EN: Identities borrowed from codec roots. / RU: Идентичности из корней кодека. */
    Names names_;     /* EN: Owned copies for wire-name collision detection. / RU: Копии для выявления совпадений имён при записи. */
    Objects objects_; /* EN: Per-Dictionary identity set. / RU: Множество идентичностей отдельного словаря. */

  public:


    /* EN: Record one wire key under the shared work and remaining memory limits.
     * Reject duplicate names or identities before publishing another pair.
     * RU: Запомнить ключ в пределах бюджета работы и остатка памяти. Отклонить
     * повторное имя или объект до публикации следующей пары. */
    FVM_Result record(const FVM_Value &key, FVM_ExecutionWorkScope &work, size_t &remaining)
    {
        const FVM_Result step = work.step();
        if (step != FVM_OK)
        {
            return step;
        }
        if (key.type == FVM_VALUE_OBJECT && key.object)
        {
            if (remaining < sizeof(Objects::entry))
            {
                return FVM_OUT_OF_MEMORY;
            }
            remaining -= sizeof(Objects::entry);
            bool &present = objects_[reinterpret_cast<uintptr_t>(key.object)];
            if (present)
            {
                return FVM_INVALID_ARGUMENT;
            }
            present = true;
            return FVM_OK;
        }
        if (key.type != FVM_VALUE_STRING)
        {
            return FVM_UNSUPPORTED;
        }
        const size_t size = fvm_value_string_size(&key);
        if (remaining < sizeof(Names::entry) || size > remaining - sizeof(Names::entry))
        {
            return FVM_OUT_OF_MEMORY;
        }
        remaining -= sizeof(Names::entry) + size;
        const FVM_Result charged = charge_byte_array(work, size);
        if (charged != FVM_OK)
        {
            return charged;
        }
        bool &present = names_[fvm_detail::string(key.string, size)];
        if (present)
        {
            return FVM_INVALID_ARGUMENT;
        }
        present = true;
        return FVM_OK;
    }
};
}
#endif
