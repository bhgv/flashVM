/* Copyright (c) 2026 bhgv
 * EN: Allocation-free counted binary/text conversions for native hosts and VM adapters.
 * RU: Преобразования бинарных данных и строк заданной длины для хоста и VM без выделения.
 */
#ifndef FLASHVM_BINARY_TEXT_H
#define FLASHVM_BINARY_TEXT_H
#include "flashvm.h"

#ifdef __cplusplus
extern "C" {
#endif


/* EN: Canonical RFC 4648 alphabets, not URL-safe or MIME variants.
 * RU: Канонические алфавиты RFC 4648, не варианты URL-safe или MIME. */
typedef enum FVM_BinaryTextFormat
{
    FVM_BINARY_TEXT_BASE64 = 1, /* Padded base64, section 4 / Base64 с padding, раздел 4. */
    FVM_BINARY_TEXT_HEX = 2     /* Uppercase base16, section 8 / Base16 в верхнем регистре, раздел 8. */
} FVM_BinaryTextFormat;


/* EN: Encode input_bytes borrowed bytes in format to caller-owned output.
 * output_capacity is bytes, excluding any terminator (none is written).
 * output=NULL, capacity=0 queries the exact required size in written.
 * Otherwise capacity must suffice. input may be NULL only if length is zero.
 * Input, output and written must not overlap and input must remain stable.
 * On FVM_INVALID_ARGUMENT (format, pointers, overflow, capacity), output
 * and written are unchanged. No allocation, shared state or owner thread.
 * RU: Кодировать input_bytes заимствованных байтов в format в буфер output.
 * output_capacity — байты без терминатора (он не записывается).
 * output=NULL, capacity=0 — запрос точного размера в written.
 * Иначе нужен достаточный буфер. input=NULL только при нулевой длине.
 * input, output и written не перекрываются, вход не меняется во время вызова.
 * При FVM_INVALID_ARGUMENT (формат, указатели, переполнение, ёмкость)
 * output и written неизменны. Нет выделения, общего состояния или потока-владельца. */
FVM_API FVM_Result fvm_binary_text_encode(FVM_BinaryTextFormat format,
    const void *input, size_t input_bytes, char *output,
    size_t output_capacity, size_t *written);


/* EN: Decode text_bytes counted ASCII characters, first validating all input.
 * Accept canonical padded base64 (including zero pad bits) or even-count hex
 * in either case. Reject whitespace, NUL, alternate alphabets and bad padding.
 * output=NULL, capacity=0 validates and queries decoded size; otherwise write
 * only when capacity suffices. Zero length accepts NULL input. Buffers and
 * written must be disjoint; input stable. Invalid input/capacity leaves both
 * output and written unchanged. No allocation or shared state.
 * RU: Декодировать text_bytes символов ASCII с предварительной проверкой всех.
 * Принимать канонический base64 с padding (нулевые pad bits) или чётное
 * число hex-цифр любого регистра. Отклонять пробелы, NUL, другие алфавиты
 * и неверный padding. output=NULL, capacity=0 — проверка и запрос длины;
 * иначе запись только при достаточной ёмкости. NULL input при длине 0.
 * Буферы и written не перекрываются; вход стабилен. При ошибке output и
 * written неизменны. Нет выделения или общего состояния. */
FVM_API FVM_Result fvm_binary_text_decode(FVM_BinaryTextFormat format,
    const char *input, size_t text_bytes, void *output,
    size_t output_capacity, size_t *written);

#ifdef __cplusplus
}
#endif
#endif
