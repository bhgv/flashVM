# fvm_game_input_set_available

[English](FVM_GAME_INPUT_SET_AVAILABLE.md) · [Обзор](GAME_INPUT_HOST.ru.md)

Объявить наличие хостового провайдера контроллеров у контекста.

## Синтаксис

```c
#include "flashvm/game_input.h"

FVM_Result fvm_game_input_set_available(FVM_Context *context, int available);
```

## Аргументы

context: живой [FVM_Context](../src/core/runtime.hpp#L380), принадлежащий вызывающему потоку. available: ровно 0 или 1. Начально 0. При включении лениво выделяется ограниченный реестр; повторное включение сохраняет устройства. Отключение логически удаляет все подключения, сохраняя счётчик маркеров. Без callback и операций OS.

## Результат и ошибки

OK; INVALID_ARGUMENT при неверном состоянии/флаге; OUT_OF_MEMORY при отказе выделения реестра.

## Владение, поток и доступность

C89/C++98, библиотека flashvm. Только поток владельца; не вызывать при GC/удалении. Хост отвечает за разрешения и OS-устройства. Вызов не исполняет скрипт и не открывает устройства; копии принадлежат контексту. Без требований к SDL/Clutter/GUI.

[Проверка из исходников](../tests/game_input.c) · [Реализация](../src/multimedia/input/game_input.cpp) · [Заголовок](../include/flashvm/game_input.h).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:380](../src/core/runtime.hpp#L380) |
| `fvm_game_input_set_available` | function | [include/flashvm/game_input.h:52](../include/flashvm/game_input.h#L52) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
