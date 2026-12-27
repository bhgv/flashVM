/* Copyright (c) 2026 bhgv
 * EN: Encode and recover an original binary message without VM or allocation.
 * RU: Закодировать и восстановить исходное бинарное сообщение без VM и выделения.
 */
#include "flashvm/binary_text.h" /* EN: Shared host codec. RU: Общий кодек хоста. */
#include <stdio.h>              /* EN: Print counted text. RU: Вывод строки заданной длины. */
#include <string.h>             /* EN: Check decoded bytes. RU: Проверить восстановленные байты. */


/* EN: Demonstrate one encode/decode pair; return 0 on success, 1 on error.
 * RU: Показать одну пару преобразований; 0 при успехе, 1 при ошибке. */
int main(void)
{ /* EN: All storage belongs to this caller. RU: Все буферы принадлежат вызывающему. */
    const unsigned char message[] = {0, 0x41, 0xff}; /* EN: Three original bytes. RU: Три исходных байта. */
    char text[8];                  /* EN: Space for up to eight encoded chars. RU: До восьми символов. */
    unsigned char restored[3];    /* EN: Exact binary destination. RU: Точный бинарный приёмник. */
    size_t size = 0;              /* EN: Measured or written length. RU: Измеренная или записанная длина. */
    size_t decoded = 0;           /* EN: Recovered byte count. RU: Число восстановленных байтов. */

    /* EN: Query the exact text capacity without writing a byte.
     * RU: Запросить точную ёмкость строки без записи байтов. */
    if (fvm_binary_text_encode(FVM_BINARY_TEXT_BASE64, message, sizeof(message), 0, 0, &size) != FVM_OK ||
        size > sizeof(text))
    { /* EN: No output is published on failure. RU: При отказе результат не публикуется. */
        return 1; /* EN: Signal the host. RU: Сообщить хосту. */
    } /* EN: Capacity is now known. RU: Ёмкость известна. */
    /* EN: Write exactly size characters, without a NUL terminator.
     * RU: Записать ровно size символов без NUL. */
    if (fvm_binary_text_encode(FVM_BINARY_TEXT_BASE64, message, sizeof(message), text, sizeof(text), &size) != FVM_OK)
    { /* EN: Check status before reading output. RU: Проверить статус перед чтением результата. */
        return 1; /* EN: Encoding failed. RU: Ошибка кодирования. */
    } /* EN: The original bytes remain unchanged. RU: Исходные байты неизменны. */
    printf("Base64: %.*s\n", (int)size, text); /* EN: Counted conversion. RU: Вывод по длине. */

    /* EN: Decode the whole text, validate before writing, and compare the bytes.
     * RU: Декодировать всю строку, проверить до записи и сравнить байты. */
    if (fvm_binary_text_decode(FVM_BINARY_TEXT_BASE64, text, size, restored, sizeof(restored), &decoded) != FVM_OK ||
        decoded != sizeof(message) || memcmp(message, restored, sizeof(message)) != 0)
    { /* EN: A conversion error or mismatch is a failed example. RU: Любое несовпадение — ошибка примера. */
        return 1; /* EN: Return failure. RU: Вернуть отказ. */
    } /* EN: Round trip confirmed. RU: Обратное преобразование подтверждено. */

    /* EN: Select base16 through the same ABI and reuse the text buffer.
     * RU: Выбрать base16 через тот же ABI и использовать прежний буфер. */
    if (fvm_binary_text_encode(FVM_BINARY_TEXT_HEX, message, sizeof(message), text, sizeof(text), &size) != FVM_OK)
    { /* EN: Check before printing. RU: Проверить до вывода. */
        return 1; /* EN: Return failure. RU: Вернуть отказ. */
    } /* EN: Hex output is ready. RU: Hex-результат готов. */
    printf("Hex: %.*s\n", (int)size, text); /* EN: Canonical uppercase. RU: Канонический верхний регистр. */
    printf("Restored: %lu bytes\n", (unsigned long)decoded); /* EN: Actual decoded count. RU: Фактическое число байтов. */
    return 0; /* EN: No owned dynamic resources remain. RU: Динамических ресурсов нет. */
} /* EN: End of tutorial. RU: Конец примера. */
