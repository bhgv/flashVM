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
и проверяет согласие пользователя и допустимость источника. Скрипт
предлагает только имя файла, а хост самостоятельно управляет путём и
вводом-выводом. Хост передаёт доступные метаданные платформы и доставляет
события после возврата из обработчика запроса.

## Диалог выбора в настольном плеере Linux

GTK 3.20 и новее позволяет выбирать один файл через `FileReference.browse()`
или несколько через `FileReferenceList.browse()` в автономном плеере Linux.
Явно включите диалог для оконного запуска в X11 или Wayland.

```sh
FLASHVM_FILE_CHOOSER=gtk3 ./flashvm_player movie.swf
```

Вызывайте `browse()` прямо из обработчика основной кнопки мыши или
физического нажатия клавиши без автоповтора. Плеер одновременно держит
один диалог и доставляет результат потоку-владельцу VM после ответа диалога.
В фильтрах поддерживаются `description` и шаблоны `extension`, разделённые
точками с запятой. После выбора обычного файла доступны имя, расширение,
размер и дата изменения. Плеер освобождает пути файлов после публикации
метаданных. Закрытие диалога вызывает `onCancel`. Для передачи файлов и
браузерных вызовов по-прежнему нужно встраивающее приложение. Если GTK
отсутствует, запуск без окна или переменная не задана, диалог отключён.

[Нативный тест Linux](../frontend/tests/native_file_chooser.py) использует
GTK и XTest на отдельном дисплее X11. Укажите его в
`FLASHVM_NATIVE_CHOOSER_TEST_DISPLAY` при запуске тестов
`flashvm_native_file_chooser_*` с включённым `FVM_DESKTOP_WINDOW_TESTS`.
[Реализация диалога Linux](../frontend/linux/file_chooser.c)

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
| `fvm_avm1_file_list_select` | function | [include/flashvm/avm1_file_reference.h:113](../include/flashvm/avm1_file_reference.h#L113) |
| `fvm_avm1_file_select` | function | [include/flashvm/avm1_file_reference.h:104](../include/flashvm/avm1_file_reference.h#L104) |
| `fvm_avm1_set_external_host` | function | [include/flashvm/avm1_external.h:35](../include/flashvm/avm1_external.h#L35) |
<!-- source-links:end -->
