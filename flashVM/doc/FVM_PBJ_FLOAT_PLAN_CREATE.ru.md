# fvm_pbj_float_plan_create

[English](FVM_PBJ_FLOAT_PLAN_CREATE.md) · [План PBJ](PBJ_FLOAT_PLAN.ru.md) · [Туториал](../examples/embedding/pbj_float/README.ru.md)

Заголовок: [flashvm/pbj_float.h](../include/flashvm/pbj_float.h). Библиотека: flashvm. C90 / C++98; с версии 0.2585.

```c
FVM_Result fvm_pbj_float_plan_create(const FVM_Pbj *source,
                                    FVM_PbjFloatPlan **out,
                                    FVM_PbjFloatInfo *info);
```

Скомпилировать живой структурный каталог PBJ в собственный конечный float-план. **source:** обязательная заимствованная неизменяемая программа [fvm_pbj_open](FVM_PBJ_OPEN.ru.md), действительна до возврата. **out:** обязательное отдельное записываемое место дескриптора. **info:** обязательная отдельная [FVM_PbjFloatInfo](../include/flashvm/pbj_float.h#L29); input_count/output_count — точные количества float-ячеек, operation_count — число декодированных команд всех ветвей; ограниченные IF/ELSE/ENDIF проверяются пересечением масок инициализации обоих банков. При успехе оба выхода получают план и значения; источник можно сразу освободить. При замене прежнего плана сохранить и освободить его отдельно.

**Результат:** [FVM_OK](../include/flashvm/flashvm.h#L44); [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) для NULL, отсутствия версии/выхода/команд, пересечения объявлений или чтения/выхода неинициализированного регистра; [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48) для неподдерживаемого хоста/версии формата, типа, маски, кода, регистра, неконечной константы или предела профиля; [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46) при нехватке памяти. При ошибке оба выхода неизменны. Нет I/O, обратных вызовов или VM roots. Синхронно, независимо от других планов; при общих чтениях источник должен оставаться жив. Освобождать через [fvm_pbj_float_plan_destroy](FVM_PBJ_FLOAT_PLAN_DESTROY.ru.md).

При нескольких поддержанных выходах float последнее объявление определяет output_count и публикуемые ячейки независимо от номера регистра. Предыдущие выходы должны быть допустимыми и не пересекаться; их ячейки остаются неинициализированными до записи шейдером. Неявного чтения из них нет. [Общий типизированный запрос](FVM_PBJ_LAST_OUTPUT.ru.md).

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
| `fvm_pbj_float_plan_create` | function | [include/flashvm/pbj_float.h:43](../include/flashvm/pbj_float.h#L43) |
| `fvm_pbj_float_plan_destroy` | function | [include/flashvm/pbj_float.h:65](../include/flashvm/pbj_float.h#L65) |
| `fvm_pbj_open` | function | [include/flashvm/pbj.h:70](../include/flashvm/pbj.h#L70) |
| `FVM_PbjFloatInfo` | struct | [include/flashvm/pbj_float.h:29](../include/flashvm/pbj_float.h#L29) |
| `FVM_PbjFloatPlan` | struct | [src/capi/pbj_float_private.h:116](../src/capi/pbj_float_private.h#L116) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
