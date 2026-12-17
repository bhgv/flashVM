# fvm_avm1_external_invoke

[English](FVM_AVM1_EXTERNAL_INVOKE.md) · [AVM1](AVM1_HOST_SERVICES.ru.md)

```c
FVM_Result fvm_avm1_external_invoke(FVM_Context *context, const char *name, unsigned int argc, const FVM_Value *args, FVM_Value *out);
```

Вызывает разрешённую функцию скрипта в потоке-владельце context. Передайте имя с завершающим NUL, количество и заимствованный массив аргументов и место для результата. Для результата действуют обычные правила вызова функции VM. Удерживайте управляемые значения, если они нужны после сборки.

Неизвестное или удалённое имя даёт [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49). Ошибочные аргументы дают [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47). Результаты и исключения скрипта возвращаются по правилам обычного вызова функции VM.

Функция AS3 выполняется в домене приложений, в котором была
зарегистрирована. Если `ExternalInterface.marshallExceptions` равно false
(значение по умолчанию AS3), исключение очищается и вызов возвращает null
с успешным статусом. При true исключение передаётся вызывающей стороне.
[Доставка вызова](../src/standard/external_interface.cpp)

[C ABI](../include/flashvm/avm1_external.h) · [Source / Исходник](../src/standard/external_interface.cpp)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_avm1_external_invoke` | function | [include/flashvm/avm1_external.h:44](../include/flashvm/avm1_external.h#L44) |
| `FVM_Context` | struct | [src/core/runtime.hpp:371](../src/core/runtime.hpp#L371) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_Value` | struct | [include/flashvm/value.h:26](../include/flashvm/value.h#L26) |
<!-- source-links:end -->
