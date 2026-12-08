/* Copyright (c) 2026 bhgv
 * EN: Locate counted tables in a borrowed AVM2 ABC image.
 * RU: Находить таблицы с длинами в заимствованном образе ABC для AVM2.
 */
#ifndef FVM_AVM2_ABC_HPP
#define FVM_AVM2_ABC_HPP
#include "flashvm/flashvm.h"


/* EN: Offsets from the beginning of the original ABC payload.
 * RU: Смещения от начала исходного блока ABC. */
struct FVM_ABCLayout
{
    size_t scripts;                 /* First script_info record. */
    size_t bodies;                  /* First method_body_info record. */
    unsigned long script_count;     /* Number of script records. */
    unsigned long body_count;       /* Number of method bodies. */
};


/* EN: Read the 46.16 table layout within data and size, writing layout only
 * on success. No allocation, bytecode verification or runtime binding.
 * RU: Прочитать таблицы версии 46.16 в диапазоне data и size, записав layout
 * при успехе. Без выделения памяти, проверки инструкций и связывания. */
FVM_Result fvm_abc_read(const unsigned char *data, size_t size, FVM_ABCLayout &layout);

#endif
