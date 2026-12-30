# fvm_game_input_status

[English](FVM_GAME_INPUT_STATUS.md) · [Обзор](GAME_INPUT_HOST.ru.md)

Прочитать доступность хоста и число подключённых устройств.

## Синтаксис

```c
#include "flashvm/game_input.h"

FVM_Result fvm_game_input_status(FVM_Context *context, int *available, unsigned int *count);
```

## Аргументы

context: живой [FVM_Context](../src/core/runtime.hpp#L382), принадлежащий вызывающему потоку. available и count — обязательные выходные указатели. Без провайдера результат 0,0. При работающем провайдере без устройств — 1,0.

## Результат и ошибки

OK или INVALID_ARGUMENT; без выделения.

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
| `FVM_Context` | struct | [src/core/runtime.hpp:382](../src/core/runtime.hpp#L382) |
| `fvm_game_input_status` | function | [include/flashvm/game_input.h:57](../include/flashvm/game_input.h#L57) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
