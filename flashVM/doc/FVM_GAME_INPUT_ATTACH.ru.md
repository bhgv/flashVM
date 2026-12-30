# fvm_game_input_attach

[English](FVM_GAME_INPUT_ATTACH.md) · [Обзор](GAME_INPUT_HOST.ru.md)

Зарегистрировать одно подключение и скопировать описания и начальные значения.

## Синтаксис

```c
#include "flashvm/game_input.h"

FVM_Result fvm_game_input_attach(FVM_Context *context, const char *id, const char *name,
    unsigned int count, const FVM_GameInputControlInfo *controls, FVM_GameInputHandle *handle);
```

## Аргументы

context: живой [FVM_Context](../src/core/runtime.hpp#L382), принадлежащий вызывающему потоку. id и name — читаемые UTF-8 строки с NUL, соответственно до 63 и 127 байт без NUL; id непустой и уникальный среди живых устройств. name может быть пустым. count: 0–64; controls указывает на count записей с точным struct_size (NULL при count=0). У каждого контрола уникальный непустой id до 63 байт и конечные minimum ≤ value ≤ maximum. handle — обязательный выход, меняется только при успехе. Новый маркер выделяется в порядке подключения.

## Результат и ошибки

OK; UNSUPPORTED без включённого провайдера; OUT_OF_MEMORY при 16 устройствах или исчерпании маркеров; INVALID_ARGUMENT при неверных описаниях/ID. При ошибке реестр не меняется.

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
| `fvm_game_input_attach` | function | [include/flashvm/game_input.h:67](../include/flashvm/game_input.h#L67) |
| `FVM_GameInputControlInfo` | struct | [include/flashvm/game_input.h:38](../include/flashvm/game_input.h#L38) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
