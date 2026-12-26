/* Copyright (c) 2026 bhgv
 * [GC:] EN: Shared rollback of native display properties for compound transforms.
 * RU: Общий откат нативных свойств сцены для составных преобразований.
 */
#ifndef FVM_TRANSFORM_TRANSACTION_HPP
#define FVM_TRANSFORM_TRANSACTION_HPP
#include "movieclip_storage.hpp"

namespace fvm_transform_detail
{


/* [GC:] EN: Snapshot both destination maps before any compound mutation. The
 * caller must keep a native barrier and must not run guest callbacks after
 * construction. The final operation may publish non-map ownership edges only
 * after all fallible operations succeed; this class restores only maps.
 * RU: Скопировать обе карты цели до составного изменения. Вызывающий
 * удерживает нативный барьер и не запускает гостевые callback после создания.
 * Последняя операция публикует связи вне карт лишь после всех возможных
 * отказов; данный класс восстанавливает только карты. */
class CopyTransaction
{
    FVM_Object &clip_; /* Destination public properties. / Открытые свойства цели. */
    FVM_Object &state_; /* Private native state. / Закрытое нативное состояние. */
    fvm_movieclip_storage::Properties properties_; /* Public snapshot. / Копия открытой карты. */
    fvm_movieclip_storage::Properties private_; /* Private snapshot. / Копия закрытой карты. */
    bool committed_; /* Successful compound mutation. / Успешная составная запись. */

    CopyTransaction(const CopyTransaction &);
    CopyTransaction &operator=(const CopyTransaction &);

public:


    /* EN: Complete both allocating snapshots before mutation.
     * RU: Завершить оба выделения копий до изменения. */
    CopyTransaction(FVM_Object &clip, FVM_Object &state)
        : clip_(clip), state_(state), properties_(clip.properties), private_(state.properties), committed_(false)
    {
    }


    /* EN: Mark success without allocation. / RU: Отметить успех без выделения. */
    void commit()
    {
        committed_ = true;
    }


    /* [GC:] EN: Restore original maps with nonallocating swaps.
     * RU: Восстановить исходные карты обменом без выделения. */
    ~CopyTransaction()
    {
        if (!committed_)
        {
            clip_.properties.swap(properties_);
            state_.properties.swap(private_);
        }
    }
};
}

#endif
