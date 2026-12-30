# fvm_game_input_device_at

[English](FVM_GAME_INPUT_DEVICE_AT.md) · [Обзор](GAME_INPUT_HOST.ru.md)

Копировать устройство по текущему индексу перечисления.

## Синтаксис

```c
#include "flashvm/game_input.h"

FVM_Result fvm_game_input_device_at(FVM_Context *context, unsigned int index, FVM_GameInputDeviceInfo *out);
```

## Аргументы

context: живой [FVM_Context](../src/core/runtime.hpp#L381), принадлежащий вызывающему потоку. index с нуля среди подключённых устройств. out обязателен, struct_size=sizeof(*out). Содержит маркер, id/name и control_count; нет указателей внутрь VM.

## Результат и ошибки

OK; NOT_FOUND при отсутствии индекса/провайдера; INVALID_ARGUMENT при неверном выходе или контексте. Выход не меняется при ошибке.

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
| `fvm_game_input_device_at` | function | [include/flashvm/game_input.h:94](../include/flashvm/game_input.h#L94) |
| `FVM_GameInputDeviceInfo` | struct | [include/flashvm/game_input.h:26](../include/flashvm/game_input.h#L26) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
