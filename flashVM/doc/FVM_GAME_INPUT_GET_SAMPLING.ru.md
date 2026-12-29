# fvm_game_input_get_sampling

[English](FVM_GAME_INPUT_GET_SAMPLING.md) · [Обзор](GAME_INPUT_HOST.ru.md)

Прочитать действующее enabled и запрошенный интервал перед опросом
физического контроллера. Вызов не запрашивает разрешений и не опрашивает аппаратуру.

## Синтаксис

```c
#include "flashvm/game_input.h"
FVM_Result fvm_game_input_get_sampling(FVM_Context *context, FVM_GameInputHandle handle,
    int *enabled, unsigned long *interval);
```

## Аргументы

context: живой контекст потока владельца. handle: ненулевой живой маркер.
enabled: указатель на int; значение 1 только при запрошенном enabled гостя
и доступности хоста, иначе 0. interval: указатель на unsigned long, интервал
в мс (0..2147483647, по умолчанию 0). Ноль означает выборку по реальному кадру.
Оба выхода обязательны.

## Результат и ошибки

OK; INVALID_ARGUMENT при неверном контексте, нулевом маркере или NULL
выходе; NOT_FOUND при неизвестном/устаревшем маркере. Ошибка не меняет выходы.

## Владение и потоки

С версии 0.2788, C89/C++98, библиотека flashvm. Только поток владельца,
вне GC и удаления. Без выделения, callback и сохранения указателей.

## Пример

При OK и enabled=1 опросить контроллер и предложить полный снимок с
монотонным временем хоста. Планировщик решит, станет ли он выборкой.
При выключенном устройстве не предлагать значения.

[Предложение](FVM_GAME_INPUT_OFFER.ru.md) · [Гостевой API](AVM2_GAME_INPUT.ru.md) ·
[Тест](../tests/game_input.c) · [Реализация](../src/multimedia/input/game_input_sampling.cpp).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:379](../src/core/runtime.hpp#L379) |
| `fvm_game_input_get_sampling` | function | [include/flashvm/game_input.h:125](../include/flashvm/game_input.h#L125) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
