/* Copyright (c) 2027 bhgv
 * EN: Reuse exact SMD bind positions and ordered influences during import.
 * RU: Переиспользовать позиции и упорядоченные веса вершин при импорте SMD.
 */
#ifndef FVM_AVM2_BITMAP_SMD_INDEX_HPP
#define FVM_AVM2_BITMAP_SMD_INDEX_HPP

#include "../standard/bitmap_skin.hpp"
#include <algorithm>
#include <cstring>

namespace fvm_avm2
{
/* EN: One candidate per bucket bounds work on adversarial input. A collision
 * only loses a reuse opportunity. Flat normals and colors stay per corner.
 * RU: Один кандидат на ячейку ограничивает работу на любых данных. Коллизия
 * только снижает повторное использование. Нормали и цвета остаются у граней. */
class SmdPointIndex
{
    fvm_detail::vector<uint32_t> slots_; /* Point number plus one / Индекс точки плюс один. */

    /* EN: Mix exactly the bytes compared below, excluding padding and unused links.
     * RU: Смешать только сравниваемые байты без выравнивания и незанятых полей. */
    static uint32_t mix(uint32_t hash, const double *data, size_t count)
    {
        const unsigned char *p = reinterpret_cast<const unsigned char *>(data);
        for (size_t i = 0; i < count * sizeof(*data); ++i)
        {
            hash = (hash ^ p[i]) * 16777619U;
        }
        return hash;
    }

public:
    /* EN: Scale the temporary cache to the source, up to 256 KiB per reader.
     * RU: Масштабировать временную таблицу по входу до 256 КиБ на загрузчик. */
    explicit SmdPointIndex(size_t bytes) : slots_(std::min<size_t>(65536, 1 + bytes / 32))
    {
        std::fill(slots_.begin(), slots_.end(), 0U);
    }


    /* EN: Accept a validated point within the existing face index budget.
     * Keep indices, never pointers into the growing vertex storage.
     * RU: Принять проверенную точку в пределах бюджета индексов граней.
     * Хранить индексы без указателей на растущий массив вершин. */
    size_t add(FvmBitmapSkin &skin, const FvmSkinPoint &value)
    {
        const uint32_t key = mix(mix(2166136261U, value.rest, 3), value.links, value.length);
        uint32_t &slot = slots_[key % slots_.size()];
        if (slot)
        {
            const FvmSkinPoint &old = skin.points[slot-1];
            if (value.length == old.length && !std::memcmp(value.rest, old.rest, sizeof(value.rest)) &&
                !std::memcmp(value.links, old.links, value.length * sizeof(double)))
            {
                return slot-1;
            }
        }
        skin.points.push_back(value);
        slot = static_cast<uint32_t>(skin.points.size());
        return slot-1;
    }
};
}
#endif
