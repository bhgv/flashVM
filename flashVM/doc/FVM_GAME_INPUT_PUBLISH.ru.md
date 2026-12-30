# fvm_game_input_publish

[English](FVM_GAME_INPUT_PUBLISH.md) · [Обзор](GAME_INPUT_HOST.ru.md)

Опубликовать полный согласованный снимок без входа в гостевой код. Это немедленная публикация готовой выборки без расписания. Для сырых данных с ограничением частоты используйте [offer](FVM_GAME_INPUT_OFFER.ru.md).

## Синтаксис

```c
#include "flashvm/game_input.h"

FVM_Result fvm_game_input_publish(FVM_Context *context, FVM_GameInputHandle handle,
    unsigned int count, const double *values);
```

## Аргументы

context: живой [FVM_Context](../src/core/runtime.hpp#L381), принадлежащий вызывающему потоку. handle обозначает подключение. count равен зарегистрированному числу; values указывает на столько double (NULL при count=0). Каждое значение в конечном замкнутом интервале описания. Без обрезки, выделения и сохранения указателя.

## Результат и ошибки

OK; NOT_FOUND для устаревшего маркера; UNSUPPORTED для подключённого, но недоступного маркера; INVALID_ARGUMENT при неверной длине, контексте или значениях, включая NaN/бесконечность. При ошибке прежний снимок сохраняется полностью.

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
| `FVM_Context` | struct | [src/core/runtime.hpp:381](../src/core/runtime.hpp#L381) |
| `fvm_game_input_publish` | function | [include/flashvm/game_input.h:116](../include/flashvm/game_input.h#L116) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
