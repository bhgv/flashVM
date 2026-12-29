# fvm_game_input_set_usable

[English](FVM_GAME_INPUT_SET_USABLE.md) · [Обзор](GAME_INPUT_HOST.ru.md)

Задать возможность получения выборок живого контроллера без удаления
идентичности или изменения перечисления.

## Синтаксис

```c
#include "flashvm/game_input.h"

FVM_Result fvm_game_input_set_usable(FVM_Context *context, FVM_GameInputHandle handle, int usable);
```

## Аргументы

context: живой [`FVM_Context`](../src/core/runtime.hpp#L379) вызывающего потока. handle: ненулевой маркер
подключения из attach. usable: 0 при временной недоступности, 1 при
доступности (начальное состояние). Другие значения отклоняются.

## Результат и ошибки

OK; NOT_FOUND для неизвестного/устаревшего маркера; INVALID_ARGUMENT при
нулевом маркере, недопустимом контексте или флаге. Повторное состояние ничего
не меняет. Без выделения памяти. Переход сбрасывает ожидающие отметки CHANGE,
сохраняя метаданные и последнюю выборку. Публикация недоступного маркера
возвращает UNSUPPORTED.

## Владение, поток и доступность

С версии 0.2787, C89/C++98, библиотека flashvm. Только поток владельца, вне
GC и удаления. Скрипт не исполняется, OS-устройства не открываются.
Хост обнаруживает потерю и восстановление; [гостевой мост](AVM2_GAME_INPUT.ru.md)
доставляет DEVICE_UNUSABLE при следующем опросе владельца, не внутри вызова.

## Пример

При временной недоступности драйвера задать usable=0; после восстановления
задать 1 и опубликовать следующий полный снимок, проверяя результат каждого
вызова. Отключать маркер только при реальном исчезновении подключения.

[Чтение](FVM_GAME_INPUT_GET_USABLE.ru.md) · [Публикация](FVM_GAME_INPUT_PUBLISH.ru.md)
· [Тест C90](../tests/game_input.c) · [Реализация](../src/multimedia/input/game_input.cpp).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:379](../src/core/runtime.hpp#L379) |
| `fvm_game_input_set_usable` | function | [include/flashvm/game_input.h:82](../include/flashvm/game_input.h#L82) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
