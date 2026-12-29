# fvm_avm1_microphone_enhanced_request

[English](FVM_AVM1_MICROPHONE_ENHANCED_REQUEST.md) · [Enhanced Microphone](AVM2_MICROPHONE_ENHANCED.ru.md)

Скопировать проверенный целый запрос. Идентичный ожидающий запрос объединяется; идентичные подтверждённые параметры без ожидающего запроса ничего не меняют. Изменённый запрос заменяет старый ticket. Это не результат конфигурации DSP.

Заголовок: `flashvm/avm1_microphone.h`; линковать FlashVM.

```c
FVM_Result fvm_avm1_microphone_enhanced_request(FVM_Context *context, FVM_Object *microphone,
    const FVM_MicrophoneEnhancedOptions *requested);
```

context — владелец при/между вызовами гостя вне GC/завершения. microphone — живой текущий получатель; requested — инициализированная структура с поддерживаемым режимом и верными полями (см. adapter). [FVM_OK](../include/flashvm/flashvm.h#L44) принят/ничего не менять, [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) нет адаптера/не текущий получатель, [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) неверные контекст/запись/параметры, [FVM_ERROR](../include/flashvm/flashvm.h#L45) исчерпана последовательность ticket. Без сохранения указателей и вызова устройства.

## Пример

```c
options.echo_path_ms = 256;
FVM_Result result = fvm_avm1_microphone_enhanced_request(context, microphone, &options);
```

[Реализация](../src/standard/microphone_enhanced.inc) · [API](API_INDEX.ru.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_avm1_microphone_enhanced_request` | function | [include/flashvm/avm1_microphone.h:160](../include/flashvm/avm1_microphone.h#L160) |
| `FVM_Context` | struct | [src/core/runtime.hpp:379](../src/core/runtime.hpp#L379) |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_MicrophoneEnhancedOptions` | struct | [include/flashvm/avm1_microphone.h:116](../include/flashvm/avm1_microphone.h#L116) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_Object` | struct | [src/core/runtime.hpp:232](../src/core/runtime.hpp#L232) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
