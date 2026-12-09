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
    unsigned long method_count;     /* Number of method signatures. */
    unsigned long script_count;     /* Number of script records. */
    unsigned long body_count;       /* Number of method bodies. */
};


/* EN: Borrow one validated method body; the ABC image owns the code bytes.
 * RU: Представление проверенного тела метода; код принадлежит образу ABC. */
struct FVM_ABCBody
{
    unsigned long method;           /* Index in method_info. */
    unsigned long max_stack;        /* Declared operand-stack depth. */
    unsigned long local_count;      /* Count of local registers, including the receiver. */
    unsigned long initial_scope;    /* Scope depth on entry. */
    unsigned long max_scope;        /* Declared total scope-stack depth. */
    const unsigned char *code;      /* Borrowed bytecode. */
    unsigned long code_size;        /* Count of bytecode bytes. */
};


/* EN: Read a script initializer or method body at a record offset. Start at
 * layout.scripts or layout.bodies and use the corresponding count. Advance the
 * offset and publish the result only on success. Use the same image as layout.
 * RU: Прочитать инициализатор скрипта или тело метода по смещению записи.
 * Начать с layout.scripts или layout.bodies и использовать соответствующее
 * число записей. Результат и смещение меняются только при успехе.
 * Образ должен совпадать с тем, из которого получен layout. */
FVM_Result fvm_abc_read_script(const unsigned char *data, size_t size, unsigned long methods,
                              size_t &offset, unsigned long &initializer);
FVM_Result fvm_abc_read_body(const unsigned char *data, size_t size, unsigned long methods,
                            size_t &offset, FVM_ABCBody &out);


/* EN: Read the 46.16 table layout within data and size, writing layout only
 * on success. No allocation, bytecode verification or runtime binding.
 * RU: Прочитать таблицы версии 46.16 в диапазоне data и size, записав layout
 * при успехе. Без выделения памяти, проверки инструкций и связывания. */
FVM_Result fvm_abc_read(const unsigned char *data, size_t size, FVM_ABCLayout &layout);

#endif
