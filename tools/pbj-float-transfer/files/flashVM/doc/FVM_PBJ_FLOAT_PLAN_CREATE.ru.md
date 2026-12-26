# fvm_pbj_float_plan_create

[English](FVM_PBJ_FLOAT_PLAN_CREATE.md) · [План PBJ](PBJ_FLOAT_PLAN.ru.md) · [Туториал](../examples/embedding/pbj_float/README.ru.md)

Заголовок: [flashvm/pbj_float.h](../include/flashvm/pbj_float.h). Библиотека: flashvm. C90 / C++98; с версии 0.2585.

```c
FVM_Result fvm_pbj_float_plan_create(const FVM_Pbj *source,
                                    FVM_PbjFloatPlan **out,
                                    FVM_PbjFloatInfo *info);
```

Скомпилировать живой структурный каталог PBJ в собственный конечный float-план. **source:** обязательная заимствованная неизменяемая программа [fvm_pbj_open](FVM_PBJ_OPEN.ru.md), действительна до возврата. **out:** обязательное отдельное записываемое место дескриптора. **info:** обязательная отдельная FVM_PbjFloatInfo; input_count/output_count — точные количества float-ячеек, operation_count — число декодированных команд. При успехе оба выхода получают план и значения; источник можно сразу освободить. При замене прежнего плана сохранить и освободить его отдельно.

**Результат:** FVM_OK; FVM_INVALID_ARGUMENT для NULL, отсутствия версии/выхода/команд, пересечения объявлений или чтения/выхода неинициализированного регистра; FVM_UNSUPPORTED для неподдерживаемого хоста/версии формата, типа, маски, кода, регистра, неконечной константы или предела профиля; FVM_OUT_OF_MEMORY при нехватке памяти. При ошибке оба выхода неизменны. Нет I/O, обратных вызовов или VM roots. Синхронно, независимо от других планов; при общих чтениях источник должен оставаться жив. Освобождать через [fvm_pbj_float_plan_destroy](FVM_PBJ_FLOAT_PLAN_DESTROY.ru.md).
