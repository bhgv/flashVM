# fvm_binary_text_encode

[English](FVM_BINARY_TEXT_ENCODE.md) · [Описание](BINARY_TEXT.ru.md) · [Туториал](../examples/embedding/binary_text/README.ru.md)

## Синтаксис

```c
#include "flashvm/binary_text.h"

FVM_Result fvm_binary_text_encode(FVM_BinaryTextFormat format,
    const void *input, size_t input_bytes, char *output,
    size_t output_capacity, size_t *written);
```

Линковать с FlashVM либо отдельно собрать C90-реализацию
[`binary_text.c`](../src/capi/binary_text.c).

## Параметры и результат

| Параметр | Договор |
| --- | --- |
| format | [FVM_BINARY_TEXT_BASE64](../include/flashvm/binary_text.h#L18) (RFC 4648 с padding) или [FVM_BINARY_TEXT_HEX](../include/flashvm/binary_text.h#L19) (верхний регистр). Без значения по умолчанию. |
| input | Заимствованные неизменяемые бинарные данные; NULL только при input_bytes=0. |
| input_bytes | Число байтов, кодек не определяет длину автоматически. |
| output | Записываемый буфер вызывающего; NULL с нулевой ёмкостью для запроса длины. |
| output_capacity | Число записываемых байтов текста; NUL не добавляется. |
| written | Ненулевой указатель на size_t вызывающего; точное число символов при успехе, неизменен при отказе. |

Буферы и written не перекрываются. Вызывающий предоставляет корректную
память указанного размера. [FVM_OK](../include/flashvm/flashvm.h#L44) — успех, в том числе пустой результат.
[FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) — неизвестный формат, неверные NULL-аргументы,
переполнение вычисления размера или недостаточная ёмкость; ни один
байт выхода и written не изменяются. Нет скрытых выделений, callback,
контекста, привязки к потоку или I/O.

Для запроса передайте NULL/0 в output/capacity, проверьте размер против
бюджета хоста и предоставьте соответствующий буфер. Если нужна C-строка,
выделите один дополнительный байт и сами допишите NUL.

См. [fvm_binary_text_decode](FVM_BINARY_TEXT_DECODE.ru.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_BINARY_TEXT_BASE64` | enum constant | [include/flashvm/binary_text.h:18](../include/flashvm/binary_text.h#L18) |
| `fvm_binary_text_decode` | function | [include/flashvm/binary_text.h:56](../include/flashvm/binary_text.h#L56) |
| `fvm_binary_text_encode` | function | [include/flashvm/binary_text.h:37](../include/flashvm/binary_text.h#L37) |
| `FVM_BINARY_TEXT_HEX` | enum constant | [include/flashvm/binary_text.h:19](../include/flashvm/binary_text.h#L19) |
| `FVM_BinaryTextFormat` | enum | [include/flashvm/binary_text.h:16](../include/flashvm/binary_text.h#L16) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
