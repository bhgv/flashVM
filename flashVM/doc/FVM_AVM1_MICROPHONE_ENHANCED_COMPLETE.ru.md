# fvm_avm1_microphone_enhanced_complete

[English](FVM_AVM1_MICROPHONE_ENHANCED_COMPLETE.md) · [Enhanced Microphone](AVM2_MICROPHONE_ENHANCED.ru.md)

Завершить взятый запрос. Ненулевой effective описывает реальные применённые установки; null отклоняет, сохраняя прежнее состояние. Новые запросы и замена/отзыв аннулируют старые ticket; отклонение старого ответа не отменяет внешние изменения устройства.

Заголовок: `flashvm/avm1_microphone.h`; линковать FlashVM.

```c
FVM_Result fvm_avm1_microphone_enhanced_complete(FVM_Context *context, unsigned long ticket,
    const FVM_MicrophoneEnhancedOptions *effective);
```

context — безопасная точка владельца вне гостя и GC. ticket — точный ненулевой последний взятый ticket; effective — верные копируемые фактические параметры или null. [FVM_OK](../include/flashvm/flashvm.h#L44) завершён, [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) устаревший/невзятый ticket либо нет источника, [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) неверные контекст/ticket/параметры. Неверные параметры оставляют запрос незавершённым; без выделений и гостевого callback.

## Пример

```c
FVM_Result result = fvm_avm1_microphone_enhanced_complete(context, ticket, &actual_options);
```

[Реализация](../src/standard/microphone_enhanced.inc) · [API](API_INDEX.ru.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_avm1_microphone_enhanced_complete` | function | [include/flashvm/avm1_microphone.h:180](../include/flashvm/avm1_microphone.h#L180) |
| `FVM_Context` | struct | [src/core/runtime.hpp:380](../src/core/runtime.hpp#L380) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_MicrophoneEnhancedOptions` | struct | [include/flashvm/avm1_microphone.h:116](../include/flashvm/avm1_microphone.h#L116) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
