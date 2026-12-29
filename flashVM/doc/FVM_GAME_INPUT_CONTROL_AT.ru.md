# fvm_game_input_control_at

[English](FVM_GAME_INPUT_CONTROL_AT.md) · [Обзор](GAME_INPUT_HOST.ru.md)

Копировать описание контрола и его последнее принятое значение.

## Синтаксис

```c
#include "flashvm/game_input.h"

FVM_Result fvm_game_input_control_at(FVM_Context *context, FVM_GameInputHandle handle,
    unsigned int index, FVM_GameInputControlInfo *out);
```

## Аргументы

context: живой [FVM_Context](../src/core/runtime.hpp#L380), принадлежащий вызывающему потоку. handle обозначает это подключение; index с нуля и меньше control_count; out обязателен с точным struct_size. Пределы и значение в единицах описания хоста (нет неявной нормализации).

## Результат и ошибки

OK; NOT_FOUND при отсутствии контрола/устройства; INVALID_ARGUMENT при неверном выходе, нулевом маркере или контексте. Выход не меняется при ошибке. Для недоступного подключённого маркера возвращаются метаданные и последняя принятая выборка; отдельно проверяйте доступность.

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
| `fvm_game_input_control_at` | function | [include/flashvm/game_input.h:104](../include/flashvm/game_input.h#L104) |
| `FVM_GameInputControlInfo` | struct | [include/flashvm/game_input.h:38](../include/flashvm/game_input.h#L38) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
