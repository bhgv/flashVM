# fvm_game_input_detach

[English](FVM_GAME_INPUT_DETACH.md) · [Обзор](GAME_INPUT_HOST.ru.md)

Удалить одно живое подключение, уплотнив порядок перечисления.

## Синтаксис

```c
#include "flashvm/game_input.h"

FVM_Result fvm_game_input_detach(FVM_Context *context, FVM_GameInputHandle handle);
```

## Аргументы

context: живой [FVM_Context](../src/core/runtime.hpp#L379), принадлежащий вызывающему потоку. handle — ненулевой маркер данного контекста, полученный при attach. Маркеры остальных устройств не меняются. Переподключение даже с тем же ID создаёт новый маркер.

## Результат и ошибки

OK; NOT_FOUND при устаревшем/отсутствующем подключении; INVALID_ARGUMENT при нулевом маркере или недопустимом контексте.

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
| `FVM_Context` | struct | [src/core/runtime.hpp:379](../src/core/runtime.hpp#L379) |
| `fvm_game_input_detach` | function | [include/flashvm/game_input.h:72](../include/flashvm/game_input.h#L72) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
