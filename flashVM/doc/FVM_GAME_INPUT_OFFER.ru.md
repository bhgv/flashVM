# fvm_game_input_offer

[English](FVM_GAME_INPUT_OFFER.md) · [Обзор](GAME_INPUT_HOST.ru.md)

Предложить реальный полный сырой снимок контроллера для выборок по
расписанию VM вместо немедленной публикации готовой выборки.

## Синтаксис

```c
#include "flashvm/game_input.h"
FVM_Result fvm_game_input_offer(FVM_Context *context, FVM_GameInputHandle handle,
    double milliseconds, unsigned int count, const double *values);
```

## Аргументы

context: живой контекст владельца. handle: ненулевой живой маркер.
milliseconds: конечное неотрицательное монотонное время хоста в мс,
неубывающее у одного подключения даже при смене enabled/интервала.
count: точное число зарегистрированных контролов (0..64), values: указатель
на столько double в порядке описаний, NULL только при count=0. Все значения
конечны и в своих пределах.

## Результат и ошибки

OK означает допустимое предложение, не обязательно принятую выборку.
При нулевом интервале сохраняется последнее предложение до реального
кадра. При положительном интервале принимается первое предложение и
следующие с интервалом не меньше запрошенного после последнего принятия.
Пропущенные предложения не меняют принятые значения, но продвигают
монотонные часы проверки. INVALID_ARGUMENT при неверном контексте,
нулевом маркере, времени, числе или значениях; NOT_FOUND для устаревшего
маркера; UNSUPPORTED для эффективно выключенного устройства. Ошибка не
меняет состояние.

## Владение и потоки

С версии 0.2788, C89/C++98, библиотека flashvm. Только поток владельца,
вне GC и удаления. Без выделения на предложение или вызова гостя. В
кадровом режиме значения копируются до возврата; указатель не хранится.
Не создаёт нативный драйвер или отдельный поток часов.

## Пример

После [чтения параметров](FVM_GAME_INPUT_GET_SAMPLING.ru.md) предложить
текущий полный физический снимок с монотонным временем хоста. При
интервале 10 мс допустимые предложения во времена 100, 105, 110
принимают 100 и 110; 105 пропускается. Не смешивать с
[публикацией](FVM_GAME_INPUT_PUBLISH.ru.md) готовых выборок, кроме
намеренной замены ожидающего сырого состояния.

[Гостевой API](AVM2_GAME_INPUT.ru.md) · [Проверка ABC](../tests/avm2_game_input_sampling_test.inc) ·
[Реализация](../src/multimedia/input/game_input_sampling.cpp).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:381](../src/core/runtime.hpp#L381) |
| `fvm_game_input_offer` | function | [include/flashvm/game_input.h:137](../include/flashvm/game_input.h#L137) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
