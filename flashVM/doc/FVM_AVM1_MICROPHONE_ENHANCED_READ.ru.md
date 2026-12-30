# fvm_avm1_microphone_enhanced_read

[English](FVM_AVM1_MICROPHONE_ENHANCED_READ.md) · [Enhanced Microphone](AVM2_MICROPHONE_ENHANCED.ru.md)

Скопировать подтверждённые параметры. Ожидающий подтверждения запрос не меняет снимок. Без вызова устройства и блокировок.

Заголовок: `flashvm/avm1_microphone.h`; линковать FlashVM.

```c
FVM_Result fvm_avm1_microphone_enhanced_read(FVM_Context *context, FVM_Object *microphone,
    FVM_MicrophoneEnhancedOptions *out);
```

context — владелец, можно при выполнении гостя вне GC/завершения. microphone — текущий живой получатель этого контекста, заимствован на вызов. out — инициализированная структура. [FVM_OK](../include/flashvm/flashvm.h#L44) при копировании, [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) без адаптера или для нетекущего получателя, [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) при неверном контексте/выходе/размере; при ошибке выход не меняется.

## Пример

```c
FVM_MicrophoneEnhancedOptions options;
fvm_avm1_microphone_enhanced_init(&options);
FVM_Result result = fvm_avm1_microphone_enhanced_read(context, microphone, &options);
```

[Реализация](../src/standard/microphone_enhanced.inc) · [API](API_INDEX.ru.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_avm1_microphone_enhanced_init` | function | [include/flashvm/avm1_microphone.h:128](../include/flashvm/avm1_microphone.h#L128) |
| `fvm_avm1_microphone_enhanced_read` | function | [include/flashvm/avm1_microphone.h:150](../include/flashvm/avm1_microphone.h#L150) |
| `FVM_Context` | struct | [src/core/runtime.hpp:381](../src/core/runtime.hpp#L381) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_MicrophoneEnhancedOptions` | struct | [include/flashvm/avm1_microphone.h:116](../include/flashvm/avm1_microphone.h#L116) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_Object` | struct | [src/core/runtime.hpp:234](../src/core/runtime.hpp#L234) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
