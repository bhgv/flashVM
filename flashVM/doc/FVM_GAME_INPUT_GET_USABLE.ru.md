# fvm_game_input_get_usable

[English](FVM_GAME_INPUT_GET_USABLE.md) · [Обзор](GAME_INPUT_HOST.ru.md)

Прочитать хостовую доступность одного живого подключения независимо от
флага enabled гостя и поддержки провайдера в целом.

## Синтаксис

```c
#include "flashvm/game_input.h"

FVM_Result fvm_game_input_get_usable(FVM_Context *context, FVM_GameInputHandle handle, int *out);
```

## Аргументы

context: живой [`FVM_Context`](../src/core/runtime.hpp#L382) вызывающего потока. handle: ненулевой живой
маркер подключения из attach. out: указатель на int; при успехе 0 означает
временную недоступность, 1 — доступность.

## Результат и ошибки

OK; NOT_FOUND для неизвестного/устаревшего маркера; INVALID_ARGUMENT при
нулевом out, нулевом маркере или недопустимом контексте. При ошибке выход
не изменяется.

## Владение, поток и доступность

С версии 0.2787, C89/C++98, библиотека flashvm. Только поток владельца, вне GC
и удаления. Нет выделения, callback или сохранения указателя out. Вызов
не запрашивает разрешений и не опрашивает аппаратуру.

## Пример

Прочитать доступность перед публикацией выборки; публиковать, только когда
чтение успешно и out равен 1. Это текущее объявленное состояние, а не
гарантия работоспособности аппаратуры при следующем OS-вызове.

[Установка](FVM_GAME_INPUT_SET_USABLE.ru.md) · [Тест C90](../tests/game_input.c)
· [Реализация](../src/multimedia/input/game_input.cpp).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:382](../src/core/runtime.hpp#L382) |
| `fvm_game_input_get_usable` | function | [include/flashvm/game_input.h:87](../include/flashvm/game_input.h#L87) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
