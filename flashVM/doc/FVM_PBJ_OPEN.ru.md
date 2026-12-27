# fvm_pbj_open

[English](FVM_PBJ_OPEN.md) · [Декодер PBJ](PBJ_RECORDS.ru.md)

Заголовок: [flashvm/pbj.h](../include/flashvm/pbj.h). Библиотека: flashvm. C90 / C++98; с версии 0.2584.

```c
FVM_Result fvm_pbj_open(const unsigned char *data, size_t size,
                       FVM_Pbj **out, size_t *error_offset);
```

Скопировать непустой поток байтов PBJ во владение и построить неизменяемый каталог записей. Использовать до семантической проверки; это не исполнение или валидатор шейдера.

| Параметр | Значение |
| --- | --- |
| data | Заимствованные непрерывные байты, доступны и неизменны до возврата. Не NULL. |
| size | Число байтов, 1–1 048 576. |
| out | Обязательный указатель на записываемое место для дескриптора. При успехе получает новую программу во владение; освобождать через [fvm_pbj_close](FVM_PBJ_CLOSE.ru.md). При замене прежнего дескриптора сохранить и освободить его отдельно. |
| error_offset | Необязательное место для байтового смещения, отдельно от out/входа. При неверном входе или неизвестной записи получает начало записи, конец потока при незакрытом IF или первый sample неизвестной текстуры; ноль при неверных аргументах. Не меняется при успехе, нехватке памяти или неподдерживаемой ширине байта хоста. |

**Результат:** [FVM_OK](../include/flashvm/flashvm.h#L44) при успехе структуры; [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) при неверных аргументах, неполной/неверной записи или превышении пределов; [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48) при неизвестном/неподдержанном коде или типе (включая NOP) либо байте хоста не в 8 бит; [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46) при нехватке памяти. При любой ошибке `*out` не меняется. Нет I/O, callbacks или VM/GC roots. Синхронно выделяет память и ограниченно разбирает, без общего изменяемого состояния.

Полный рабочий вызов — в [туториале](../examples/embedding/pbj_records/README.ru.md).

Для различения конца данных и иных отказов используйте [fvm_pbj_open_diagnostic](FVM_PBJ_OPEN_DIAGNOSTIC.ru.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Pbj` | struct | [src/capi/pbj_private.h:25](../src/capi/pbj_private.h#L25) |
| `fvm_pbj_close` | function | [include/flashvm/pbj.h:134](../include/flashvm/pbj.h#L134) |
| `fvm_pbj_open` | function | [include/flashvm/pbj.h:70](../include/flashvm/pbj.h#L70) |
| `fvm_pbj_open_diagnostic` | function | [include/flashvm/pbj.h:88](../include/flashvm/pbj.h#L88) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
