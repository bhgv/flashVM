# C90 · Согласование настроек адаптера enhanced microphone

[English](README.md) · [API](../../../doc/AVM2_MICROPHONE_ENHANCED.ru.md) · [main.c](main.c)

Программа использует только публичный C API. Создаёт runtime и контекст
владельца, устанавливает стандартные классы, регистрирует имя тестового
микрофона. Метод Microphone.get находит живой объект VM; он удерживается
активным источником до отзыва. Изначально чтение enhanced-параметров даёт
[FVM_NOT_FOUND](../../../include/flashvm/flashvm.h#L49) даже при наличии микрофона.

Следующие вызовы инициализируют копию конфигурации и регистрируют явно
тестовый адаптер (full duplex и headset). Реальный хост сперва
инициализировал бы настоящий DSP. Программа запрашивает смену режима и
эхотракта, проверяет, что применённые параметры ещё не менялись, берёт
ожидающий запрос и подтверждает принятые значения. Независимый снимок теперь
содержит подтверждённый режим и эхотракт 256 мс. Неудачную конфигурацию
устройства отклонить с effective = null. Отозвать адаптер, отозвать источник,
уничтожить контекст и runtime. Все вызовы выполняются в потоке владельца.

Конфигурация: FVM_BUILD_EXAMPLES=ON и FVM_BUILD_TESTS=ON. Запуск:

```sh
cmake --build . --target flashvm_examples_embedding_enhanced_microphone_main
ctest -V -R '^flashvm_examples_embedding_enhanced_microphone_main$'
```

Ожидается PASS C90 enhanced microphone negotiation (fixture, not physical AEC).
В примере намеренно нет захвата, процессора эха и PCM. Для настоящего
захвата подавать обработанные блоки через
[API блока](../../../doc/FVM_AVM1_MICROPHONE_FRAME.ru.md).
См. [урок AS3](../../actionscript/swf12_enhanced_microphone/README.ru.md)
для гостевой стороны тех же операций.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../../../include/flashvm/flashvm.h#L49) |
<!-- source-links:end -->
