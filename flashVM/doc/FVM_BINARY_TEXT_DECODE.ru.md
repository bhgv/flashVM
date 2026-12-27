# fvm_binary_text_decode

[English](FVM_BINARY_TEXT_DECODE.md) · [Описание](BINARY_TEXT.ru.md) · [Туториал](../examples/embedding/binary_text/README.ru.md)

## Синтаксис

```c
#include "flashvm/binary_text.h"

FVM_Result fvm_binary_text_decode(FVM_BinaryTextFormat format,
    const char *input, size_t text_bytes, void *output,
    size_t output_capacity, size_t *written);
```

Линковать с FlashVM либо с автономной C90-[реализацией](../src/capi/binary_text.c).

## Параметры и результат

| Параметр | Договор |
| --- | --- |
| format | [FVM_BINARY_TEXT_BASE64](../include/flashvm/binary_text.h#L18) или [FVM_BINARY_TEXT_HEX](../include/flashvm/binary_text.h#L19). Без значения по умолчанию. |
| input | Заимствованный неизменяемый ASCII-текст; NULL только при нулевой длине. Терминатор не нужен. |
| text_bytes | Точное число байтов, встроенный NUL не допускается. |
| output | Записываемый бинарный буфер вызывающего; NULL с нулевой ёмкостью для проверки и запроса длины. |
| output_capacity | Доступные бинарные байты. Кроме запроса, не меньше декодированной длины. |
| written | Ненулевой указатель на size_t вызывающего; точное число байтов при успехе, неизменен при ошибке. |

Вход, выход и written не перекрываются. Память должна соответствовать
указанным размерам. Длина Base64 кратна четырём; padding только в конце,
неиспользуемые биты нулевые. Hex требует чётной длины и принимает цифры
обоих регистров. Пробелы, другие алфавиты и неверный текст отклоняются.
Нулевая длина допустима.

[FVM_OK](../include/flashvm/flashvm.h#L44) — успех. [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) — неверный формат, NULL-аргументы,
некорректный ввод либо малая ёмкость. Вся строка проверяется до записи,
в том числе при запросе размера. При ошибке выход и written не изменяются.
Нет выделений, callback, контекста, привязки к потоку или I/O.
Бинарный результат может включать нулевые байты; используйте возвращённую длину.

См. [fvm_binary_text_encode](FVM_BINARY_TEXT_ENCODE.ru.md).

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
