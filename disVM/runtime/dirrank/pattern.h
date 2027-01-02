/* Copyright (c) 2027 bhgv
 * EN: Request-local pattern code and Unicode matching.
 * RU: Код маски текущего запроса и сопоставление Unicode.
 */
#ifndef DVM_DIRECTORY_PATTERN_H
#define DVM_DIRECTORY_PATTERN_H
#include <stddef.h>
#include <stdint.h>

enum { DVM_PATTERN_LIMIT = 128, DVM_PATTERN_CODE = 4 * DVM_PATTERN_LIMIT + 8 };

/* EN: Compact Thompson instructions. Consuming instructions reference an atom.
 * RU: Компактные инструкции Томпсона. Инструкция чтения ссылается на атом. */
typedef struct DvmPatternInstruction
{
    uint16_t next; /* Primary successor. */
    uint16_t other; /* Second successor or atom index, by opcode. */
    uint8_t op; /* Operation defined in pattern.c. */
} DvmPatternInstruction;

/* EN: Immutable code and operands after compilation, owned by one request.
 * RU: Неизменные после компиляции код и операнды текущего запроса. */
typedef struct DvmPattern
{
    DvmPatternInstruction code[DVM_PATTERN_CODE]; /* Compiled instructions. */
    uint32_t low[DVM_PATTERN_LIMIT]; /* Literal or first scalar of each class range. */
    uint32_t high[DVM_PATTERN_LIMIT]; /* Last scalar of each class range. */
    uint16_t start; /* Entry instruction. */
    uint16_t count; /* Instruction count, including the unused zero slot. */
    uint16_t atoms; /* Used literal and range operands. */
    int all; /* Empty glob or wildcard. */
} DvmPattern;

/* EN: Compile a UTF-8 glob, re: expression or text: literal. Return zero on syntax error.
 * RU: Скомпилировать UTF-8 glob, re: или text:. При ошибке синтаксиса вернуть ноль. */
int dvm_pattern_compile(DvmPattern *pattern, const unsigned char *text, int length);

/* EN: Match decoded scalars against the complete name without allocating.
 * RU: Сопоставить декодированные символы со всем именем без выделения памяти. */
int dvm_pattern_match(const DvmPattern *pattern, const uint32_t *name, int size);

/* EN: Decode one UTF-8 scalar with strict validation and commit the cursor on success.
 * RU: Декодировать символ UTF-8. Сдвинуть позицию только при успехе. */
int dvm_pattern_scalar(const unsigned char *src, int count, int *cursor);

/* EN: Fold the same ASCII and Russian letters as the chooser's existing masks.
 * RU: Привести регистр ASCII и русских букв по правилам текущих масок. */
uint32_t dvm_pattern_fold(uint32_t scalar);
#endif
