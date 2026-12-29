# fvm_avm1_microphone_enhanced_take

[English](FVM_AVM1_MICROPHONE_ENHANCED_TAKE.md) · [Enhanced Microphone](AVM2_MICROPHONE_ENHANCED.ru.md)

Однократно взять самый новый ожидающий запрос с ненулевым уникальным ticket контекста. Взятие не является подтверждением. Применить в адаптере до следующего гостевого вызова или отменять устаревшие асинхронные операции.

Заголовок: `flashvm/avm1_microphone.h`; линковать FlashVM.

```c
FVM_Result fvm_avm1_microphone_enhanced_take(FVM_Context *context, unsigned long *ticket,
    FVM_MicrophoneEnhancedOptions *requested);
```

context — безопасная точка владельца вне выполнения и GC. ticket — выходное целое; requested — инициализированные доступные для записи параметры. [FVM_OK](../include/flashvm/flashvm.h#L44) оба скопированы; [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) нет запроса; [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) неверные контекст, указатели или размер. При ошибке выходы не меняются. Без блокировок и выделений.

## Пример

```c
unsigned long ticket;
FVM_MicrophoneEnhancedOptions requested;
fvm_avm1_microphone_enhanced_init(&requested);
FVM_Result result = fvm_avm1_microphone_enhanced_take(context, &ticket, &requested);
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
| `fvm_avm1_microphone_enhanced_take` | function | [include/flashvm/avm1_microphone.h:170](../include/flashvm/avm1_microphone.h#L170) |
| `FVM_Context` | struct | [src/core/runtime.hpp:380](../src/core/runtime.hpp#L380) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_MicrophoneEnhancedOptions` | struct | [include/flashvm/avm1_microphone.h:116](../include/flashvm/avm1_microphone.h#L116) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
