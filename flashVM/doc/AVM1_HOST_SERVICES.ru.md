# Сервисы контейнера SWF 8

[English](AVM1_HOST_SERVICES.md) · [Совместимость SWF 1–8](SWF8_ROADMAP.ru.md)

Встраиваемое приложение может открыть выбранные нативные операции для AVM1
через `flash.external.ExternalInterface` и предоставить выбор и передачу
файлов для `flash.net.FileReference`. Изначально обработчики в контексте
отсутствуют. Хост сам определяет допустимые источники SWF и операции.

## Вызов операции контейнера

Скрипт SWF 8 может проверить доступность интерфейса перед вызовом.

```actionscript
import flash.external.ExternalInterface;
if (ExternalInterface.available) {
    trace(ExternalInterface.call("hostTitle"));
}
```

Хост устанавливает обработчик через
[fvm_avm1_set_external_host](FVM_AVM1_SET_EXTERNAL_HOST.ru.md) до запуска
скрипта. Вызов передаёт URL источника и имя операции. Хост может вернуть
название как обычное значение VM. При отказе или неизвестном имени
ActionScript получает null.

Для вызова метода скрипта из контейнера зарегистрируйте его с помощью
`ExternalInterface.addCallback(name, receiver, method)`. Хост разрешает
каждое имя. VM удерживает получателя и функцию до замены или отключения.
Хост вызывает зарегистрированный метод через
[fvm_avm1_external_invoke](FVM_AVM1_EXTERNAL_INVOKE.ru.md) в потоке-владельце.
В более ранних профилях SWF эти сервисы SWF 8 скрыты.

## Выбор и передача файлов

`FileReference.browse(filters)` запрашивает диалог выбора. Хост может
учесть список фильтров скрипта. После выбора VM получает непрозрачную
метку файла и его отображаемое имя. Вызов `upload(url)` передаёт метку
хосту. По запросу `download(url, defaultName)` хост предлагает
пользователю выбрать место сохранения. Скрипт добавляет и снимает
слушателей через `addListener` и `removeListener` и читает метаданные
`name`, `type` и `size`. Хост также может передать
`creationDate`, `modificationDate` и `creator` через
[fvm_avm1_file_select](FVM_AVM1_FILE_SELECT.ru.md). Переданная дата
представлена объектом Date. Начальные значения метаданных равны undefined.

Вызов `flash.net.FileReferenceList.browse(filters)` запрашивает диалог
множественного выбора. Хост принимает [`FVM_AVM1_FILE_BROWSE_LIST`](../include/flashvm/avm1_file_reference.h#L17) и
возвращает выбранные файлы через
[fvm_avm1_file_list_select](FVM_AVM1_FILE_LIST_SELECT.ru.md).
Слушатель получает список и читает массив `fileList`, изначально пустой. Каждый элемент
является отдельным FileReference и может отправить файл по своей метке.
При отмене или ошибке в данных сохраняется прежний массив.

В потоке-владельце [назначьте обработчик](FVM_AVM1_SET_FILE_HOST.ru.md)
и [передавайте события](FVM_AVM1_FILE_UPDATE.ru.md). Хост разрешает URL
и самостоятельно определяет политику доступа. Скрипт
предлагает только имя файла, а хост самостоятельно управляет путём и
вводом-выводом. Хост передаёт доступные метаданные платформы и доставляет
события после возврата из обработчика запроса.

Для AS3 SWF 10 доступно дополнение [локальная загрузка](AVM2_SWF10_FILE_LOAD.ru.md) через явно расширенный setter. Прежняя привязка сохраняет своё поведение. Файловая служба Linux также поддерживает [локальное чтение SWF 10](LINUX_FILE_REFERENCE_LOAD.ru.md) независимо от HTTP.

## Диалог выбора в настольном плеере Linux

[Встроенный диалог SWF](LINUX_SWF_FILE_WINDOW.ru.md) по умолчанию позволяет
выбирать один файл через `FileReference.browse()` или несколько через
`FileReferenceList.browse()` в оконной сборке с FONTS для X11 или Wayland.
GTK 3.20 и новее можно явно выбрать как альтернативный адаптер.

```sh
FLASHVM_FILE_CHOOSER=gtk3 ./flashvm_player movie.swf
```

Вызывайте `browse()` из приложения, в том числе при инициализации или в
обработчике кнопки. Предварительный жест не нужен. Плеер одновременно держит
один диалог и доставляет результат потоку-владельцу VM после ответа диалога.
В фильтрах поддерживаются `description` и шаблоны `extension`, разделённые
точками с запятой. После выбора обычного файла доступны имя, расширение,
размер и дата изменения. Плеер освобождает пути файлов после публикации
метаданных. Закрытие диалога вызывает `onCancel`. Для браузерных вызовов
по-прежнему нужно встраивающее приложение. При запуске без окна или неподдерживаемом видеодрайвере диалога нет.
FLASHVM_FILE_CHOOSER=off отключает локальный адаптер. При отсутствии переменной
используется SWF; NO_FONTS отключает его без перехода на GTK.

[Нативный тест Linux](../frontend/tests/native_file_chooser.py) использует
XTest и выбранное окно SWF или GTK на отдельном дисплее X11. Укажите его в
`FLASHVM_NATIVE_CHOOSER_TEST_DISPLAY` при запуске тестов
`flashvm_native_file_chooser_*` с включённым `FVM_DESKTOP_WINDOW_TESTS`.
[Реализация диалога Linux](../frontend/linux/file_chooser.c)

## Передача файлов в настольном плеере Linux

Со встроенным поставщиком HTTP автономный адаптер FileReference передаёт
файлы до 16 МиБ по абсолютному адресу HTTP(S). Относительный адрес требует
HTTP(S) base вызывающего фильма. Браузерные проверки same-origin и cross-domain
в этом адаптере отключены. Перенаправления для передачи файлов отключены.
Другие HTTP API сохраняют прежнюю политику. Запускайте доверенные приложения.

Вызовите `upload(url)` у выбранного FileReference. Для FileReferenceList
вызовите `upload(url)` у каждого элемента. Плеер обрабатывает запросы по
порядку и сразу начинает передачу. Запрос может исходить из `onSelect`
или выполняться позже без жеста или дополнительного подтверждения.
Нативная запись выбора удерживает дескриптор выбранного обычного файла и его идентификаторы.
Плеер проверяет изменение файла до и после чтения, затем отправляет
multipart POST с частью `Filedata`. Устаревшие разрешения освобождаются
при следующих выборах, все оставшиеся — при закрытии контекста. Путь
в SWF или на сервер не передаётся.

Вызовите `download(url, defaultName)`, пока адаптер свободен.
Диалог сохранения определяет путь
до сетевого запроса. Плеер удерживает открытый каталог во время фоновой
загрузки. Linux `O_TMPFILE` сохраняет байты в безымянный файл в этом
каталоге. Владелец публикует его после получения полного успешного ответа.
Публикация завершается ошибкой, если файловая система или процесс не может
связать временный файл либо конечное имя уже существует. Это также защищает
запись, созданную другим процессом во время загрузки. Отмена освобождает
неопубликованные данные.

`onOpen` сообщает о запуске рабочего потока. При скачивании поступает
число принятых байтов. При отправке после успешной доставки поступает
размер выбранного файла. `onComplete` вызывается после отправки файла
или публикации скачанного файла. `onHTTPError` сообщает об ответе HTTP
при неудачной отправке. Ошибка скачивания сообщает `onIOError`.
Отказ пользователя в нативном диалоге вызывает `onCancel`.

[API проверки разрешений](FVM_AVM1_FILE_LIVE_SELECTIONS.ru.md) · [Реализация передачи](../frontend/linux/file_transfer.c) · [Нативный тест loopback](../frontend/tests/native_file_transfer.py)

[Реализация](../src/standard/external_interface.cpp) ·
[Привязки FileReference](../src/standard/file_reference.cpp) ·
[Привязки FileReferenceList](../src/standard/file_reference_list.cpp) ·
[Регрессия контейнера](../tests/avm1_host_services.cpp) ·
[Справочник ExternalInterface](https://open-flash.github.io/mirrors/as2-language-reference/flash/external/ExternalInterface.html) ·
[Справочник FileReference](https://open-flash.github.io/mirrors/as2-language-reference/flash/net/FileReference.html) ·
[Справочник FileReferenceList](https://open-flash.github.io/mirrors/as2-language-reference/flash/net/FileReferenceList.html) ·
[Справочник FileReferenceList](https://open-flash.github.io/mirrors/as2-language-reference/flash/net/FileReferenceList.html)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_avm1_external_invoke` | function | [include/flashvm/avm1_external.h:44](../include/flashvm/avm1_external.h#L44) |
| `FVM_AVM1_FILE_BROWSE_LIST` | macro / define | [include/flashvm/avm1_file_reference.h:17](../include/flashvm/avm1_file_reference.h#L17) |
| `fvm_avm1_file_list_select` | function | [include/flashvm/avm1_file_reference.h:160](../include/flashvm/avm1_file_reference.h#L160) |
| `fvm_avm1_file_select` | function | [include/flashvm/avm1_file_reference.h:151](../include/flashvm/avm1_file_reference.h#L151) |
| `fvm_avm1_set_external_host` | function | [include/flashvm/avm1_external.h:35](../include/flashvm/avm1_external.h#L35) |
<!-- source-links:end -->
