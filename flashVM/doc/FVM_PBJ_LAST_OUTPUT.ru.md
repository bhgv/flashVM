# fvm_pbj_last_output

[English](FVM_PBJ_LAST_OUTPUT.md) · [Обзор типизированных описаний](PBJ_INFO.ru.md) · [Пример из исходников](../examples/embedding/pbj_info/README.ru.md)

Заголовок: [flashvm/pbj_info.h](../include/flashvm/pbj_info.h). Библиотека: flashvm. C90 / C++98; с 0.2608.

```c
FVM_Result fvm_pbj_last_output(const FVM_Pbj *program,
                              FVM_PbjParameterInfo *out);
```

Найти последнее объявление выхода в неизменяемом каталоге записей PBJ.
Исторический Player отличает квалификатор 2 (выход) от всех остальных
байтов (вход). Может быть несколько выходов; публикуемый выход определяет
последний **в порядке записей**, а не максимальный номер регистра.
Это типизированный структурный запрос, а не компилятор плана.
Он также позволяет хосту отличить отсутствие выхода от повреждённого
потока до создания ShaderData.

| Параметр | Назначение |
| --- | --- |
| program | Обязательный заимствованный живой неизменяемый дескриптор из [fvm_pbj_open](FVM_PBJ_OPEN.ru.md). |
| out | Обязательное отдельное место для записи описания. При успехе содержит индекс записи последнего выхода, тип, регистр, маску и заимствованное имя. См. [fvm_pbj_parameter_info](FVM_PBJ_PARAMETER_INFO.ru.md). |

**Результат:** [FVM_OK](../include/flashvm/flashvm.h#L44) при наличии описания, [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) при отсутствии
выхода, [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) при NULL. При любом отказе выходные
данные неизменны. Нет выделения, ввода/вывода, корней VM или callbacks.
С 0.2628 проход заполнения сохраняет индекс последнего выхода в неизменяемой
сводке: запрос занимает постоянное время, декодирует одно описание без
дополнительного обхода каталога и исполнения. Параллельное чтение
допустимо, пока жива программа. Имя заимствовано до
[fvm_pbj_close](FVM_PBJ_CLOSE.ru.md).

Наличие объявления выхода не гарантирует, что регистр представим,
инициализирован или поддерживается рендерером. Отдельный
[fvm_pbj_float_plan_create](FVM_PBJ_FLOAT_PLAN_CREATE.ru.md) проверяет
эти свойства для конечного CPU-профиля и использует ту же трактовку
объявлений. [ShaderData](AVM2_SWF10_SHADER_DATA.ru.md) сообщает
ArgumentError #2004 без объявления выхода. [Пример AS3](../examples/actionscript/swf10_shader_declarations/README.ru.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Pbj` | struct | [src/capi/pbj_private.h:25](../src/capi/pbj_private.h#L25) |
| `fvm_pbj_close` | function | [include/flashvm/pbj.h:134](../include/flashvm/pbj.h#L134) |
| `fvm_pbj_float_plan_create` | function | [include/flashvm/pbj_float.h:43](../include/flashvm/pbj_float.h#L43) |
| `fvm_pbj_last_output` | function | [include/flashvm/pbj_info.h:133](../include/flashvm/pbj_info.h#L133) |
| `fvm_pbj_open` | function | [include/flashvm/pbj.h:70](../include/flashvm/pbj.h#L70) |
| `fvm_pbj_parameter_info` | function | [include/flashvm/pbj_info.h:119](../include/flashvm/pbj_info.h#L119) |
| `FVM_PbjParameterInfo` | struct | [include/flashvm/pbj_info.h:60](../include/flashvm/pbj_info.h#L60) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
