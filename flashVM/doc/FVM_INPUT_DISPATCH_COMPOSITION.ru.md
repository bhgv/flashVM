# fvm_input_dispatch_composition

[English](FVM_INPUT_DISPATCH_COMPOSITION.md) · [Ввод текста](INPUT_TEXT.ru.md)

Функция C89 из `flashvm/input.h` передаёт строку чтения и выбранный вариант
системного метода ввода с учётом времени жизни фокуса.

```c
FVM_Result fvm_input_dispatch_composition(FVM_Context *context, unsigned int phase,
                                         const char *bytes, size_t size);
```

| Параметр | Назначение |
| --- | --- |
| `context` | Действующий контекст VM. Вызов выполняется в потоке владельца. |
| `phase` | [`FVM_TEXT_COMPOSITION_UPDATE`](../include/flashvm/input.h#L118) сохраняет последнюю строку чтения. [`FVM_TEXT_COMPOSITION_COMMIT`](../include/flashvm/input.h#L119) изымает её и применяет выбранный вариант. [`FVM_TEXT_COMPOSITION_CANCEL`](../include/flashvm/input.h#L120) сбрасывает строку. |
| `bytes`, `size` | Заимствованный UTF-8 и число его байтов без завершающего нуля. Предел 16 384 байта. Обновление требует хотя бы один байт. При отмене передайте нулевой указатель и размер 0. |

Контекст связывает строку чтения с текущей версией фокуса клавиатуры.
Подтверждение использует эту строку один раз. Если фокус сменился или поле
ушло со сцены, функция удаляет строку и возвращает [`FVM_OK`](../include/flashvm/flashvm.h#L44). Пустым вариантом
можно завершить композицию без правки. В AS3 при завершении композиции
`System.ime` получает событие `IMEEvent.IME_COMPOSITION` со строкой чтения.
В выбранное поле приходит отменяемое `TextEvent.TEXT_INPUT` с вариантом.
Штатный редактор применяет выделение, `restrict` и `maxChars`. После записи
правки поле отправляет `Event.CHANGE`.

Успешное выполнение или сброс устаревшего подтверждения возвращает [`FVM_OK`](../include/flashvm/flashvm.h#L44).
[`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) означает недопустимую фазу, некорректный текст,
повторный ввод во время доставки, сборку мусора или завершение контекста.
Функция передаёт ошибки выделения памяти, событий и раскладки. Ошибка
обработчика `change` сохраняет уже записанную правку.

В оконном плеере SDL2 строка чтения приходит через `SDL_TEXTEDITING`.
SDL2 2.0.22 и новее также передают расширенные пакеты редактирования.
Подтверждённый текст приходит через `SDL_TEXTINPUT`. Потеря фокуса окна
сбрасывает строку чтения. Обычный ввод UTF-8 передаётся своим вызовом.
[Адаптер SDL](../frontend/common/sdl_text_composition.inc) · [Реализация](../src/standard/text_input_dispatch.inc) · [Проверки](../tests/reference/avm2_text_composition.cpp)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:382](../src/core/runtime.hpp#L382) |
| `fvm_input_dispatch_composition` | function | [include/flashvm/input.h:128](../include/flashvm/input.h#L128) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_TEXT_COMPOSITION_CANCEL` | enum constant | [include/flashvm/input.h:120](../include/flashvm/input.h#L120) |
| `FVM_TEXT_COMPOSITION_COMMIT` | enum constant | [include/flashvm/input.h:119](../include/flashvm/input.h#L119) |
| `FVM_TEXT_COMPOSITION_UPDATE` | enum constant | [include/flashvm/input.h:118](../include/flashvm/input.h#L118) |
<!-- source-links:end -->
