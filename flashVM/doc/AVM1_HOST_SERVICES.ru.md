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

## Выбор и передача одного файла

`FileReference.browse(filters)` запрашивает диалог выбора. Хост может
учесть список фильтров скрипта. После выбора VM получает непрозрачную
метку файла и его отображаемое имя. Вызов `upload(url)` передаёт метку
хосту. По запросу `download(url, defaultName)` хост предлагает
пользователю выбрать место сохранения. Скрипт добавляет и снимает
слушателей через `addListener` и `removeListener` и читает метаданные
`name`, `type` и `size`.

В потоке-владельце [назначьте обработчик](FVM_AVM1_SET_FILE_HOST.ru.md)
и [передавайте события](FVM_AVM1_FILE_UPDATE.ru.md). Хост разрешает URL
и проверяет согласие пользователя и допустимость источника. Скрипт
предлагает только имя файла, а хост самостоятельно управляет путём и
вводом-выводом. В автономном плеере пока нет встроенного браузерного
адаптера и поставщика выбора и передачи файлов. FileReferenceList,
даты файла, creator и расширенные параметры upload остаются в работе.

[Реализация](../src/standard/external_interface.cpp) ·
[Привязки FileReference](../src/standard/file_reference.cpp) ·
[Регрессия контейнера](../tests/avm1_host_services.cpp) ·
[Справочник ExternalInterface](https://open-flash.github.io/mirrors/as2-language-reference/flash/external/ExternalInterface.html) ·
[Справочник FileReference](https://open-flash.github.io/mirrors/as2-language-reference/flash/net/FileReference.html)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_avm1_external_invoke` | function | [include/flashvm/avm1_external.h:44](../include/flashvm/avm1_external.h#L44) |
| `fvm_avm1_set_external_host` | function | [include/flashvm/avm1_external.h:35](../include/flashvm/avm1_external.h#L35) |
<!-- source-links:end -->
