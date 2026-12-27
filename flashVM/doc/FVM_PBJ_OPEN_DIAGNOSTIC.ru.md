# fvm_pbj_open_diagnostic

[English](FVM_PBJ_OPEN_DIAGNOSTIC.md) · [Декодер PBJ](PBJ_RECORDS.ru.md) · [fvm_pbj_open](FVM_PBJ_OPEN.ru.md)

Заголовок: [flashvm/pbj.h](../include/flashvm/pbj.h). Библиотека: flashvm. C90 / C++98; с 0.2607.

```c
FVM_Result fvm_pbj_open_diagnostic(const unsigned char *data, size_t size,
    FVM_Pbj **out, size_t *error_offset, FVM_PbjOpenIssue *issue);
```

Открывает независимый неизменяемый каталог записей с тем же декодером,
владением и кодами результата, что и [fvm_pbj_open](FVM_PBJ_OPEN.ru.md).
Дополнительная необязательная диагностика позволяет VM или встраивающему
приложению отличить неполную запись от другого отказа без нового прохода.

| Параметр | Назначение |
| --- | --- |
| data, size | Заимствованные непрерывные байты, 1–1 048 576; действительны до возврата. |
| out | Обязательное место для дескриптора; получает объект во владение при успехе, иначе не меняется. Освобождение: [fvm_pbj_close](FVM_PBJ_CLOSE.ru.md). |
| error_offset | Необязательное смещение; контракт как у [fvm_pbj_open](../include/flashvm/pbj.h#L70). |
| issue | Необязательное отдельное место для перечисления, не пересекающееся с входом и другими выходами. Не меняется при успехе, нехватке памяти или неподдерживаемой ширине байта. |

| Диагностика | Значение |
| --- | --- |
| [FVM_PBJ_OPEN_TRUNCATED](../include/flashvm/pbj.h#L78) | Нет обязательных байтов известной записи или терминатора; также подтверждённый случай однобайтового NOP в конце. |
| [FVM_PBJ_OPEN_OTHER](../include/flashvm/pbj.h#L77) | Некорректные аргументы (включая пустой вход), неизвестное кодирование, нарушение структуры или лимитов декодера. Сюда относится незакрытый IF из полных записей. |

**Результат:** как у [fvm_pbj_open](../include/flashvm/pbj.h#L70): [FVM_OK](../include/flashvm/flashvm.h#L44), [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47),
[FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48) или [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46). NOP остаётся неподдержанным;
длина иных кодирований NOP не угадывается. Это не общая семантическая
проверка шейдера. Нет ввода/вывода, callbacks или общего изменяемого состояния.

Общий [адаптер ShaderData](AVM2_SWF10_SHADER_DATA.ru.md) выбирает
EOFError #2030 либо ArgumentError #2004. При отказе позиция байтового
чтения и прежние опубликованные данные не меняются.

[Пример C из исходников](../examples/embedding/pbj_records/README.ru.md) ·
[Пример AS3](../examples/actionscript/swf10_shader_data/README.ru.md).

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
| `FVM_PBJ_OPEN_OTHER` | enum constant | [include/flashvm/pbj.h:77](../include/flashvm/pbj.h#L77) |
| `FVM_PBJ_OPEN_TRUNCATED` | enum constant | [include/flashvm/pbj.h:78](../include/flashvm/pbj.h#L78) |
| `FVM_PbjOpenIssue` | enum | [include/flashvm/pbj.h:76](../include/flashvm/pbj.h#L76) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
