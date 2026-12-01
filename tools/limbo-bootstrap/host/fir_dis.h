/* Copyright (c) 2026 bhgv
 * EN: Hand the retained semantic compiler's NC64 module to FIR and the linker.
 * RU: Передача модуля NC64 из семантического компилятора в FIR и линкер. */
#ifndef LIMBO_FIR_DIS_H
#define LIMBO_FIR_DIS_H


/* EN: Own a new FIR unit until limbo_fir_link. Allocation failure is fatal.
 * RU: Создать FIR до вызова limbo_fir_link. Отказ памяти фатален. */
void limbo_fir_begin(long code_count);


/* EN: Link the current unit to the retained driver's output and release it.
 * RU: Слинковать единицу в выход драйвера и освободить её. */
void limbo_fir_link(void);


/* EN: Collect retained instructions with symbolic code targets.
 * RU: Передать инструкции с символьными целями переходов. */
void limbo_fir_instructions(const Inst *instruction);


/* EN: Collect numeric fields and source-level code relocations.
 * RU: Передать числовые поля и релокации адресов кода. */
void limbo_fir_operand(long value);
void limbo_fir_word(long value);
void limbo_fir_reference(long label, int word_width);


/* EN: Copy prepared data and layout bytes into the owned FIR unit.
 * RU: Скопировать подготовленные данные и байты раскладок в FIR. */
long limbo_fir_write(Biobuf *output, const void *data, long length);
int limbo_fir_byte(Biobuf *output, int byte);
void limbo_fir_name(const char *name);
#endif
