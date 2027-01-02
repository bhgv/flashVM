/* Copyright (c) 2027 bhgv
 * EN: Processor-independent assignment of scalar virtual values.
 * RU: Архитектурно независимое размещение скалярных виртуальных значений.
 */
#ifndef FVM_AVM2_REGISTER_ALLOCATE_HPP
#define FVM_AVM2_REGISTER_ALLOCATE_HPP
#include "register_loop.hpp"
#ifdef FVM_EXPERIMENTAL_AVM2_REGISTER_LOOPS
namespace fvm_avm2
{


const unsigned int NoAssignedRegister = static_cast<unsigned int>(-1); /* Value is in a frame slot. */


/* EN: One scalar machine location, using the backend's physical ordinal.
 * RU: Одно машинное место для скаляра с номером регистра генератора. */
struct RegisterLocation
{
    unsigned int reg; /* Physical ordinal in the requested lane, or NoAssignedRegister. */
    size_t slot;      /* Transfer cell for memory or the local's home when borrowed. */
};


/* EN: Assign values in one lane. Temporaries must be disjoint from the
 * physical homes. With lanes, only values in lane are allocated by this call.
 * The caller supplies one output location per value. Additional spill cells
 * are appended to words. No register encoding or concrete platform ABI is used.
 * RU: Разместить значения одного представления. Временные регистры и
 * физические слоты не пересекаются. При наличии lanes текущий вызов
 * размещает только значения lane. Массив значений содержит место на
 * каждый виртуальный регистр. Выгрузки добавляются в конец words.
 * Кодирование регистров и соглашение конкретной платформы не используются. */
void allocate_register_values(const RegisterLoop &loop, const unsigned int *temporaries, size_t count,
    const RegisterLocation *homes, fvm_detail::vector<RegisterLocation> &values, size_t &words,
    const unsigned char *lanes = 0, unsigned char lane = 0);


}
#endif
#endif
