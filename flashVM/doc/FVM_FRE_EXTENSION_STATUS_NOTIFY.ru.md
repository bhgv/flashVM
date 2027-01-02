# fvm_fre_extension_status_notify

[English](FVM_FRE_EXTENSION_STATUS_NOTIFY.md) · [Адаптер FRE](FRE_ADAPTER.ru.md) · [Число событий](FVM_FRE_EXTENSION_STATUS_PENDING.ru.md)

Установить нативный сигнал для всех ручных и созданных AS3 экземпляров
одного живого расширения FRE. Встраивающее приложение может разбудить
владельца при отправке статуса из рабочего потока без периодического опроса.

```c
#include "flashvm/fre.h"
FVM_Result fvm_fre_extension_status_notify(FVM_FREExtension *extension,
    void (*wake)(void *), void *state);
```

Линковать с flashvm. Вызывать в свободном потоке владельца VM вне сборки
мусора и нативных обработчиков. `extension` — открытое подключённое расширение,
полученное хостом при регистрации. `wake` — заимствованный обработчик,
`state` — его заимствованный аргумент (допускается NULL). Два NULL снимают
регистрацию. Замена и снятие синхронизированы с предыдущими вызовами.

[FVM_OK](../include/flashvm/flashvm.h#L44) означает установку пары. Если очередь уже непуста, новый ненулевой
обработчик вызывается один раз до возврата. Каждая последующая успешная
[FREDispatchStatusEventAsync](FREDISPATCHSTATUSEVENTASYNC.ru.md) вызывает его.
Неверные аргументы, отсоединённое или занятое расширение, ненулевой state
при нулевом wake дают [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) без изменения регистрации.
Новая очередь или сообщение не выделяются.

Вызов идёт в потоке отправителя (при установке и непустой очереди — в
потоке владельца) под мьютексом реестра статусов. Обработчик только
неблокирующе сигнализирует нативное ожидание; нельзя входить в FlashVM,
FRE, захватывать блокировки, зависящие от FRE, или бросать исключение.
Неожиданное исключение C++ перехватывается, событие остаётся в очереди.
Снятие регистрации либо отсоединение расширения/VM отзывает сигнал до
освобождения state.

Сигнал не исполняет скрипт и не соответствует одному прочитанному событию.
Владелец проверяет [fvm_fre_extension_status_pending](FVM_FRE_EXTENSION_STATUS_PENDING.ru.md)
после обработки очереди. Ручные экземпляры используют
[fvm_fre_context_poll_status](FVM_FRE_CONTEXT_POLL_STATUS.ru.md) либо
[fvm_fre_context_dispatch_status](FVM_FRE_CONTEXT_DISPATCH_STATUS.ru.md).
Активный неприостановленный фильм AIR может вызвать
[fvm_advance](FVM_ADVANCE.ru.md) с нулём миллисекунд, доставив одно событие
AS3. Перед сном нужно перепроверить очередь; на паузе не повторять
вызов в цикле. Примитив ожидания и защита от пропущенного сигнала принадлежат
приложению. Штатный сигнал плеера автоматически не включается.

[Объявление](../include/flashvm/fre.h) · [Реализация](../src/capi/fre_status.cpp)
· [Нативная регрессия](../tests/fre_status.cpp) · [Регрессия AIR](../tests/fre_air.cpp)


## Исполняемая регрессия

В настроенном каталоге сборки FlashVM:

```sh
cmake --build . --target flashvm_tests_fre_status
./flashvm_tests_fre_status
```

Тест устанавливает нативный счётчик как сигнал, отправляет статус из другого
потока ОС, выполняет join, заменяет и снимает регистрацию, проверяет число
событий и отзывает токен при параллельной отправке. Результат — строка PASS.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_advance` | function | [include/flashvm/flashvm.h:97](../include/flashvm/flashvm.h#L97) |
| `fvm_fre_context_dispatch_status` | function | [include/flashvm/fre.h:219](../include/flashvm/fre.h#L219) |
| `fvm_fre_context_poll_status` | function | [include/flashvm/fre.h:210](../include/flashvm/fre.h#L210) |
| `fvm_fre_extension_status_notify` | function | [include/flashvm/fre.h:195](../include/flashvm/fre.h#L195) |
| `fvm_fre_extension_status_pending` | function | [include/flashvm/fre.h:203](../include/flashvm/fre.h#L203) |
| `FVM_FREExtension` | struct | [src/capi/fre_context_private.hpp:16](../src/capi/fre_context_private.hpp#L16) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
