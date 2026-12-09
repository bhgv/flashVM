/* Copyright (c) 2026 bhgv
 * EN: Worklist and validated tables for one ABC block during playback preparation.
 * RU: Очередь и проверенные таблицы блока ABC при подготовке к воспроизведению.
 */
#ifndef FVM_AVM2_PREPARE_HPP
#define FVM_AVM2_PREPARE_HPP
#include "constants.hpp"

namespace fvm_avm2
{


/* EN: Borrow one ABC's records until its callable methods are verified.
 * RU: Хранить записи одного ABC до проверки вызываемых методов. */
struct Block
{
    Constants constants;                           /* Decoded scalar and identifier pools. */
    fvm_detail::vector<FVM_ABCBody> bodies;           /* Method bodies indexed by method_info. */
    fvm_detail::vector<FVM_ABCMethod> signatures;     /* Method signatures in ABC order. */
    fvm_detail::vector<unsigned char> queued;         /* Includes compiled and pending methods. */
    fvm_detail::vector<size_t> pending;               /* ABC-local method indices to verify. */
    size_t base;                                    /* First slot in the movie's method table. */


    /* EN: Prepare count slots for an ABC at base. RU: Подготовить count записей с позиции base. */
    Block(size_t count, size_t base_index) : bodies(count), signatures(count), queued(count), base(base_index)
    {
    }


    /* EN: Add a valid local method index to the worklist once.
     * RU: Один раз добавить корректный локальный индекс метода в очередь. */
    void enqueue(size_t method)
    {
        if (!queued[method])
        {
            pending.push_back(method);
            queued[method] = 1;
        }
    }
};
}


/* EN: Verify one reachable method in block and enqueue its local callees.
 * RU: Проверить один достижимый метод block и поставить вызываемые методы в очередь. */
FVM_Result fvm_avm2_compile(FVM_AVM2Movie &movie, fvm_avm2::Block &block, size_t method, size_t limit);

#endif
