# Опорный сигнал микрофона (C90)

[English](README.md) · [Исходник](main.c) · [Руководство](../../../doc/AVM1_MICROPHONE.ru.md)

Пример регистрирует явно разрешённый синтетический микрофон в потоке владельца,
получает существующий объект скрипта, задаёт и читает запрос подавления.
Затем подаёт необязательную моно опору 4 кГц уже проигранного звука, проверяет
отказ неверной опоры, выполняет mute и отзыв. Динамик, публикация или устройство
захвата не открываются; корректный блок принят без активного получателя.
Отдельный [нативный тест](../../../tests/microphone_echo_public.cpp) проверяет
реальные обработанные PCM через прогрессивное прослушивание.

Собрать вне дерева с FVM_BUILD_EXAMPLES=ON/FVM_BUILD_TESTS=ON.

```sh
cmake --build . --target flashvm_examples_embedding_microphone_reference_main flashvm_tests_microphone_echo_public
./flashvm_examples_embedding_microphone_reference_main
ctest -R '^flashvm_tests_microphone_echo_public$' -V
```

| API | Параметры/владение |
| --- | --- |
| [fvm_avm1_set_microphone_source](../../../doc/FVM_AVM1_SET_MICROPHONE_SOURCE.ru.md) | Явное разрешение с копированием имени UTF-8; null отзывает. |
| [fvm_avm1_microphone_echo_requested](../../../doc/FVM_AVM1_MICROPHONE_ECHO_REQUESTED.ru.md) | Копия запроса сценария в память хоста; не доступность AEC. |
| [fvm_avm1_microphone_frame_with_reference](../../../doc/FVM_AVM1_MICROPHONE_FRAME_WITH_REFERENCE.ru.md) | Заимствовать захваченный PCM и опору 4 кГц; count 0–1024. Null frame — mute. |
| [fvm_avm1_microphone_rate](../../../doc/FVM_AVM1_MICROPHONE_RATE.ru.md) | Запрошенная частота захвата при наличии получателя. |
| [fvm_avm1_microphone_frame](../../../doc/FVM_AVM1_MICROPHONE_FRAME.ru.md) | Прежний API без опоры. |

PCM подаётся только в потоке владельца; VM не хранит ссылки на буферы хоста. Это не полнодуплексный адаптивный AEC.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_avm1_microphone_echo_requested` | function | [include/flashvm/avm1_microphone.h:56](../../../include/flashvm/avm1_microphone.h#L56) |
| `fvm_avm1_microphone_frame` | function | [include/flashvm/avm1_microphone.h:47](../../../include/flashvm/avm1_microphone.h#L47) |
| `fvm_avm1_microphone_frame_with_reference` | function | [include/flashvm/avm1_microphone.h:71](../../../include/flashvm/avm1_microphone.h#L71) |
| `fvm_avm1_microphone_rate` | function | [include/flashvm/avm1_microphone.h:34](../../../include/flashvm/avm1_microphone.h#L34) |
| `fvm_avm1_set_microphone_source` | function | [include/flashvm/avm1_microphone.h:27](../../../include/flashvm/avm1_microphone.h#L27) |
<!-- source-links:end -->
