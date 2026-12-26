# Загрузка локальных файлов в SWF 10

[English](AVM2_SWF10_FILE_LOAD.md) · [Служба выбора и передачи SWF 8](AVM1_HOST_SERVICES.ru.md) · [Урок](../examples/actionscript/swf10_file_load/README.ru.md)

`flash.net.FileReference` позволяет SWF запрашивать файлы, разрешённые пользователем, не раскрывая пути файловой системы коду ActionScript. В SWF 10 выбранный файл также можно загрузить в управляемый `ByteArray`. Это локальное чтение, а не отправка или скачивание через сеть. Оба движка VM вызывают одну службу потока-владельца; согласие пользователя, проверка источника, файловые дескрипторы, транспорт и фоновые операции принадлежат встраивающему приложению.

## Жизненный цикл запроса

1. Зарегистрируйте слушателей `Event.SELECT`, `Event.OPEN`, `ProgressEvent.PROGRESS`, `Event.COMPLETE`, а в рабочей программе — также `IOErrorEvent.IO_ERROR` и `SecurityErrorEvent.SECURITY_ERROR`. Вызывайте `browse()` из действия пользователя. Хост вправе отказать.
2. Хост публикует выбор через [fvm_avm1_file_select](FVM_AVM1_FILE_SELECT.ru.md). SWF получает отображаемое имя и размер; путь известен только хосту. Выбор из `FileReferenceList` использует тот же контракт непрозрачной метки.
3. После выбора вызовите [load()](AVM2_FILE_REFERENCE_LOAD.ru.md). Возможность хоста устанавливается через [fvm_avm1_set_file_host_ex](FVM_AVM1_SET_FILE_HOST_EX.ru.md). Запрос несёт URL исходного SWF и метку выбора, а не локальный путь. Политика хоста проверяет принадлежность разрешения источнику и право чтения.
4. Выйдите из обработчика запроса до отправки OPEN, PROGRESS и либо отказа, либо [fvm_avm2_file_load_complete](FVM_AVM2_FILE_LOAD_COMPLETE.ru.md). Только успешное завершение публикует `ByteArray` до вызова слушателя COMPLETE. VM копирует ровно выбранное число байтов, включая нулевые. Начальная позиция буфера равна нулю, кодировка объектов AMF3.
5. Скрипт использует [data](AVM2_FILE_REFERENCE_DATA.ru.md) как обычный управляемый буфер. Следующие принятые browse, download или load очищают прежнее свойство; отдельно удерживаемая ссылка на прежний буфер остаётся действительной. `cancel()` закрывает действующий serial. Запоздалое завершение не может перезаписать новую операцию или вызвать её слушателей.

## Доступность и ограничения

Члены `load` и `data` доступны только вызывающему SWF 10 или новее. AS1/AS2 и передачи SWF 9 используют прежний интерфейс. Старый setter не включает локальную загрузку. VM ограничивает выбранный размер бюджетом ByteArray (заданный лимит памяти либо предел SWF по умолчанию, не более uint32); хост может установить меньший предел. Хост должен читать только файл, разрешённый пользователем, проверять его идентичность и размер до и после чтения, сообщать ошибки ввода/вывода или политики; VM сама файлов не открывает. Включаемый явно [диалог Linux GTK](LINUX_FILE_REFERENCE_LOAD.ru.md) поддерживает локальное чтение без HTTP-провайдера. `FileReference.save`, прямые пути, файловые API AIR и полная совместимость песочницы Flash в этой серии не реализованы.

## Реализация

- [Жизненный цикл VM](../src/standard/file_reference_state.cpp), [привязки AS3 и завершение](../src/avm2/library_files.cpp), [допуск членов](../src/avm2/library_services.cpp), [ограниченное хранилище ByteArray](../src/avm2/byte_array_storage.cpp).
- [C ABI хоста](../include/flashvm/avm1_file_reference.h), [детерминированная проверка хоста](../tests/avm2_file_load.inc), [проверка допуска SWF 9](../tests/fixtures/avm2/swf9_spatial_gate/FileReferenceLoadGateMovie.as).
- [Роадмап R08](SWF13_3D_ROADMAP.ru.md) и [ход работ](SWF13_3D_PROGRESS.ru.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_avm1_file_select` | function | [include/flashvm/avm1_file_reference.h:130](../include/flashvm/avm1_file_reference.h#L130) |
| `fvm_avm1_set_file_host_ex` | function | [include/flashvm/avm1_file_reference.h:102](../include/flashvm/avm1_file_reference.h#L102) |
| `fvm_avm2_file_load_complete` | function | [include/flashvm/avm1_file_reference.h:115](../include/flashvm/avm1_file_reference.h#L115) |
<!-- source-links:end -->
