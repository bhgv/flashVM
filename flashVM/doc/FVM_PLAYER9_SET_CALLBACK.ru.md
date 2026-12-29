# Подключение служб хоста Player 9

[English](FVM_PLAYER9_SET_CALLBACK.md) · [План SWF 9](SWF9_COMPLETION.ru.md)

FlashVM разрешает определения печати, авторской среды, настройки текста и диагностики кучи Player 9 из ActionScript 3. Приложение может предоставить платформенные операции через обработчик в контексте владельца. Автономный плеер сообщает о недоступности печати, возвращает пустые результаты при чтении из авторской среды и оставляет снимок кучи выключенным. Подключайте авторские и диагностические службы в контексте для доверенных SWF.

## Справка C

Подключите [flashvm/player9.h](../include/flashvm/player9.h) и библиотеку FlashVM.

```c
FVM_Result fvm_player9_set_callback(FVM_Context *context,
    FVM_Player9Callback callback, void *userdata);
```

| Аргумент | Назначение |
| --- | --- |
| `context` | Действующий контекст FlashVM в потоке владельца. |
| `callback` | Синхронный [FVM_Player9Callback](../include/flashvm/player9.h#L47) или NULL для отключения. |
| `userdata` | Указатель хоста, передаваемый при вызове обработчика. FlashVM заимствует его до замены обработчика или уничтожения контекста. |

Вызывайте в потоке владельца между исполнениями скрипта. Результат [`FVM_OK`](../include/flashvm/flashvm.h#L44) означает успешное подключение. Для пустого или завершающегося контекста возвращается [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47). В скрипте или нативном обработчике возвращается [`FVM_ERROR`](../include/flashvm/flashvm.h#L45). Замена регистрации делает недействительными ранее начатые задания печати. Обработчик получает контекст, операцию, число аргументов, заимствованные аргументы, выходное значение и userdata. Ограничивайте время вызова. Копируйте данные, которые понадобятся после возврата. Управляемый результат должен принадлежать этому же контексту. Статус [`FVM_UNSUPPORTED`](../include/flashvm/flashvm.h#L48) выбирает поведение недоступной службы. Остальные ошибки передаются в VM. FlashVM блокирует вложенные обращения к этому обработчику и удерживает барьер GC на время вызова.

## Операции

Индексы в массивах начинаются с нуля. Размеры при печати задаются положительными целыми числами в пунктах.

| [`FVM_Player9Operation`](../include/flashvm/player9.h#L17) | Аргументы обработчика | Результат при успехе |
| --- | --- | --- |
| [`FVM_PLAYER9_PRINT_START`](../include/flashvm/player9.h#L19) | Без аргументов. | Array с высотой и шириной бумаги, высотой и шириной области печати и строкой `"portrait"` или `"landscape"`. При отмене верните false, null или undefined. |
| [`FVM_PLAYER9_PRINT_PAGE`](../include/flashvm/player9.h#L20) | Настройки, Sprite, необязательные Rectangle и PrintJobOptions, номер кадра. Пропущенные ссылки равны null. Кадр 0 означает текущий. | Значение снимка страницы в этом контексте. Хост захватывает страницу, пока ему доступны Sprite и нужный кадр. |
| [`FVM_PLAYER9_PRINT_SEND`](../include/flashvm/player9.h#L21) | Настройки и Array снимков в порядке добавления. | Undefined. При ошибке отправки страницы можно отправить снова. |
| [`FVM_PLAYER9_TEXT_TABLE`](../include/flashvm/player9.h#L22) | Имя и стиль шрифта, тип цвета и Array настроек. | Undefined. Настройки интерпретирует хост. |
| [`FVM_PLAYER9_HEAP_DUMP`](../include/flashvm/player9.h#L23) | Метка и снимок в виде строки заданной длины. | Undefined. В снимке общее число объектов и до 4096 записей с типом, числом свойств и слотов. Назначение данных определяет хост. |
| [`FVM_PLAYER9_MM_EXECUTE`](../include/flashvm/player9.h#L24) | Строка команды авторской среды. | Строка результата. |
| [`FVM_PLAYER9_MM_END`](../include/flashvm/player9.h#L25) | Логический признак применения изменений и строка уведомления. | Undefined. |
| [`FVM_PLAYER9_ACTIONS_LIST`](../include/flashvm/player9.h#L26) | Без аргументов. | Array идентификаторов пользовательских действий. |
| [`FVM_PLAYER9_ACTIONS_GET`](../include/flashvm/player9.h#L27) | Идентификатор действия. | Строка XML с описанием. |
| [`FVM_PLAYER9_ACTIONS_ADD`](../include/flashvm/player9.h#L28) | Идентификатор действия и строка XML с описанием. | Undefined. |
| [`FVM_PLAYER9_ACTIONS_REMOVE`](../include/flashvm/player9.h#L29) | Идентификатор действия. | Undefined. |
| [`FVM_PLAYER9_XMLUI_GET`](../include/flashvm/player9.h#L30) | Имя свойства диалога. | Строка со значением свойства. |
| [`FVM_PLAYER9_XMLUI_SET`](../include/flashvm/player9.h#L31) | Имя и значение свойства диалога. | Undefined. |
| [`FVM_PLAYER9_XMLUI_ACCEPT`](../include/flashvm/player9.h#L32), [`FVM_PLAYER9_XMLUI_CANCEL`](../include/flashvm/player9.h#L33) | Без аргументов. | Undefined. |
| [`FVM_PLAYER9_CLIPBOARD_TEXT`](../include/flashvm/player9.h#L34) | URL исходного SWF и строка UTF-8 заданной длины. | Undefined. Хост SDL принимает до 65 536 байт без внутренних нулей. |
| [`FVM_PLAYER9_SHOW_SETTINGS`](../include/flashvm/player9.h#L35) | URL исходного SWF и имя панели. По умолчанию `"default"`. | Undefined. Панель показывает хост. |
| [`FVM_PLAYER9_SYSTEM_EXIT`](../include/flashvm/player9.h#L36) | URL исходного SWF и код завершения uint в виде Number. | Undefined. Жизненным циклом процесса управляет хост. |
| [`FVM_PLAYER9_SYSTEM_PAUSE`](../include/flashvm/player9.h#L37) | URL исходного SWF. | Undefined. Успех приостанавливает планирование контекста. |
| [`FVM_PLAYER9_SYSTEM_RESUME`](../include/flashvm/player9.h#L38) | URL исходного SWF. | Undefined. Успех возобновляет планирование. |
| [`FVM_PLAYER9_CAPABILITIES_INTERNAL`](../include/flashvm/player9.h#L39) | Нет | Целое Number от 0 до 4 294 967 295. Если операция недоступна, возвращается 0, как в автономном Player 9 под Linux. |

Настройки и массив страниц, полученные от FlashVM, используйте для чтения. Задание удерживает до 4096 страниц до успешной отправки, замены или сборки мусора. Захват и очередь печати предоставляет встроившее VM приложение. В штатной сборке отсутствуют системный диалог печати, среда JSFL и программа обновления Adobe. ProductManager сообщает об отсутствии продукта. TextRenderer хранит три настройки в контексте, а таблицы сглаживания передаёт хосту. Встроенный растеризатор использует штатный конвейер текста.

Новые операции получают URL в первом аргументе. Для SWF без
адреса передаётся пустая строка. Хост может принять решение по этому
адресу. Статусы [`FVM_UNSUPPORTED`](../include/flashvm/flashvm.h#L48) и [`FVM_NOT_FOUND`](../include/flashvm/flashvm.h#L49) отклоняют
запрос без изменения состояния. Для записи в буфер обмена необходим
нативный щелчок или нажатие клавиши. Вызов вне такого ввода даёт
SecurityError #2176, а null даёт TypeError #2007.

При принятой паузе штатное продвижение кадров, опрос таймеров, доставка
пользовательского ввода и очереди LocalConnection, NetStream и remoting
приостановлены. Опрос Socket и XMLSocket продолжает работать. Таймеры
сохраняют свои сроки. После возобновления просроченный интервал
срабатывает один раз при очередном опросе. Замена обработчика или
успешная замена основного SWF также снимает паузу. Для завершения
хосту следует запланировать выход после возврата из обработчика.
[Реализация команд System](../src/avm2/system_host.cpp)

[Реализация](../src/avm2/player9_host.cpp) · [Жизненный цикл PrintJob](../src/avm2/player9_print.cpp) ·
[Исполняемая проверка](../tests/avm2_player9_host.cpp) · [Команды сборки проверки](../tests/fixtures/avm2/README.md#player-9-optional-services-and-character-sets)

См. [fvm_print_page_capture / replay / destroy](SWF37_SUBSET.ru.md#targets).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:380](../src/core/runtime.hpp#L380) |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_PLAYER9_ACTIONS_ADD` | enum constant | [include/flashvm/player9.h:28](../include/flashvm/player9.h#L28) |
| `FVM_PLAYER9_ACTIONS_GET` | enum constant | [include/flashvm/player9.h:27](../include/flashvm/player9.h#L27) |
| `FVM_PLAYER9_ACTIONS_LIST` | enum constant | [include/flashvm/player9.h:26](../include/flashvm/player9.h#L26) |
| `FVM_PLAYER9_ACTIONS_REMOVE` | enum constant | [include/flashvm/player9.h:29](../include/flashvm/player9.h#L29) |
| `FVM_PLAYER9_CAPABILITIES_INTERNAL` | enum constant | [include/flashvm/player9.h:39](../include/flashvm/player9.h#L39) |
| `FVM_PLAYER9_CLIPBOARD_TEXT` | enum constant | [include/flashvm/player9.h:34](../include/flashvm/player9.h#L34) |
| `FVM_PLAYER9_HEAP_DUMP` | enum constant | [include/flashvm/player9.h:23](../include/flashvm/player9.h#L23) |
| `FVM_PLAYER9_MM_END` | enum constant | [include/flashvm/player9.h:25](../include/flashvm/player9.h#L25) |
| `FVM_PLAYER9_MM_EXECUTE` | enum constant | [include/flashvm/player9.h:24](../include/flashvm/player9.h#L24) |
| `FVM_PLAYER9_PRINT_PAGE` | enum constant | [include/flashvm/player9.h:20](../include/flashvm/player9.h#L20) |
| `FVM_PLAYER9_PRINT_SEND` | enum constant | [include/flashvm/player9.h:21](../include/flashvm/player9.h#L21) |
| `FVM_PLAYER9_PRINT_START` | enum constant | [include/flashvm/player9.h:19](../include/flashvm/player9.h#L19) |
| `fvm_player9_set_callback` | function | [include/flashvm/player9.h:57](../include/flashvm/player9.h#L57) |
| `FVM_PLAYER9_SHOW_SETTINGS` | enum constant | [include/flashvm/player9.h:35](../include/flashvm/player9.h#L35) |
| `FVM_PLAYER9_SYSTEM_EXIT` | enum constant | [include/flashvm/player9.h:36](../include/flashvm/player9.h#L36) |
| `FVM_PLAYER9_SYSTEM_PAUSE` | enum constant | [include/flashvm/player9.h:37](../include/flashvm/player9.h#L37) |
| `FVM_PLAYER9_SYSTEM_RESUME` | enum constant | [include/flashvm/player9.h:38](../include/flashvm/player9.h#L38) |
| `FVM_PLAYER9_TEXT_TABLE` | enum constant | [include/flashvm/player9.h:22](../include/flashvm/player9.h#L22) |
| `FVM_PLAYER9_XMLUI_ACCEPT` | enum constant | [include/flashvm/player9.h:32](../include/flashvm/player9.h#L32) |
| `FVM_PLAYER9_XMLUI_CANCEL` | enum constant | [include/flashvm/player9.h:33](../include/flashvm/player9.h#L33) |
| `FVM_PLAYER9_XMLUI_GET` | enum constant | [include/flashvm/player9.h:30](../include/flashvm/player9.h#L30) |
| `FVM_PLAYER9_XMLUI_SET` | enum constant | [include/flashvm/player9.h:31](../include/flashvm/player9.h#L31) |
| `FVM_Player9Callback` | callback typedef | [include/flashvm/player9.h:47](../include/flashvm/player9.h#L47) |
| `FVM_Player9Operation` | enum | [include/flashvm/player9.h:17](../include/flashvm/player9.h#L17) |
| `fvm_print_page_capture` | function | [include/flashvm/print_page.h:45](../include/flashvm/print_page.h#L45) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
