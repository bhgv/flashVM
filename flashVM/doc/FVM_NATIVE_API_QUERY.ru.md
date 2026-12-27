# fvm_native_api_query

[English](FVM_NATIVE_API_QUERY.md) · [Описание](NATIVE_API.ru.md) · [Туториал](../examples/extending/native_api/README.ru.md)

```c
#include "flashvm/native_api.h"

FVM_Result fvm_native_api_query(unsigned long requested_version,
    unsigned long required_core_abi, FVM_NativeApiV1 *out);
```

Линковать с FlashVM (статической или разделяемой). Вызывающий уже должен
находиться в том же процессе и иметь совместимый нативный ABI хоста.

| Параметр | Описание |
| --- | --- |
| requested_version | [FVM_NATIVE_API_VERSION_1](../include/flashvm/native_api.h#L16) — версия фиксированной разметки таблицы. |
| required_core_abi | Требуемая версия ABI FVM, обычно [FVM_ABI_VERSION](../include/flashvm/flashvm.h#L25) из заголовков сборки; сравнивается с [fvm_abi_version](../include/flashvm/flashvm.h#L66)(). |
| out | Записываемая [FVM_NativeApiV1](../include/flashvm/native_api.h#L26) вызывающего, struct_size инициализируется точным sizeof. |

[FVM_OK](../include/flashvm/flashvm.h#L44) — все нативные адреса и поля версий скопированы.
[FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) — NULL или неверный размер выхода.
[FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48) — несовместимая версия таблицы или ABI ядра.
При ошибке ни одно выходное поле не меняется. Не требует контекста,
не выделяет память, не загружает код, не выдаёт разрешений, не вызывает
callback и не читает файлы. Повторный вход допустим при независимых
выходных буферах. Таблицу можно копировать локально; указатели нельзя
передавать между процессами. Вызовы соблюдают исходные ограничения
потоков и времени жизни каждой функции.

Библиотека FlashVM должна оставаться загруженной, пока используется
таблица. Запрос не удерживает библиотеку, не регистрирует и не отзывает
callback, контексты или leases модулей.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ABI_VERSION` | macro / define | [include/flashvm/flashvm.h:25](../include/flashvm/flashvm.h#L25) |
| `fvm_abi_version` | function | [include/flashvm/flashvm.h:66](../include/flashvm/flashvm.h#L66) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `fvm_native_api_query` | function | [include/flashvm/native_api.h:86](../include/flashvm/native_api.h#L86) |
| `FVM_NATIVE_API_VERSION_1` | macro / define | [include/flashvm/native_api.h:16](../include/flashvm/native_api.h#L16) |
| `FVM_NativeApiV1` | struct | [include/flashvm/native_api.h:26](../include/flashvm/native_api.h#L26) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
