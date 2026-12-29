# Чтение интерфейса Dis из FlashVM

[English](STYX_RPC_MODULE_INFO.md) · [Живая загрузка](STYX_RPC_LIVE_DIS.ru.md) · [Именованные аргументы ADT](STYX_RPC_NAMED_ADT.ru.md)

Текущий хостовый Limbo сохраняет открытую декларацию в `.dis`. Во время выполнения по ней можно найти константу, ADT, псевдоним типа, поле или прототип функции. Описание содержит исходную декларацию Limbo и индекс имён. После копирования в Object AS2 оно доступно после закрытия файла или выгрузки прокси.

| Операция | Когда использовать |
| --- | --- |
| [`vfs.moduleInfo(proxy)`](STYX_RPC_VFS_MODULEINFO.ru.md) | Прочитать точное поколение, связанное [живым `file.load()`](STYX_RPC_LIVE_DIS.ru.md) или загрузчиком смонтированных модулей |
| [`file.moduleInfo()`](STYX_RPC_FILE_MODULEINFO.ru.md) | Прочитать открытый файл `.dis` или захваченный каталог модуля `.dis` |
| [`fvm_styxrpc_dis_info`](STYX_RPC_DIS_INFO_C.ru.md) | Байты образа уже есть у встраивающего приложения |

```actionscript
var file = vfs.open("/catalogue.dis");       // Открываем образ на настроенном монтировании Styx.
var proxy = file.load();                     // Связываем скомпилированный вызываемый интерфейс.
var info = vfs.moduleInfo(proxy);            // Копируем описание именно этого поколения.
var step = info.symbol("Step");              // Ищем объявленную константу по имени.
var entry = info.symbol("Entry");            // В entry.declaration находится объявление ADT Limbo.
var answer = proxy.add(step.value);          // 84 при работе с провайдером примера.
var closed = file.close();                   // Закрываем открытый файл VFS.
var unloaded = os.unload(proxy);             // Освобождаем живой прокси после вызова.
```

Пример предполагает доступный провайдер с описанием. Справка [`info.symbol(name)`](STYX_RPC_INFO_SYMBOL.ru.md) описывает отсутствующие имена и типы значений. Методы и константы примера объявлены в [`Catalogue: module`](../../lib/styxrpc/examples/disvm/embedded-interface/catalogue.m). Скомпилированный код исполняется у владельца DisVM. FlashVM может обращаться к локальной DisVM через Unix-соединение и к сетевой через Styx TCP. Чтение образа из памяти работает также без соединения. Для интерфейсов FlashVM нужна сборка с [`FVM_ENABLE_STYXRPC`](../cmake/StyxRpc.cmake).

Исходная декларация описывает открытый API Limbo. Допуск вызова определяется проверенными типами и сигнатурами RPC. Объявление доступно по имени и в тех случаях, когда шлюз ещё не поддерживает вызовы с данным типом. [Общий формат и SDK C](../../lib/styxrpc/DIS_INTERFACE.ru.md) · [Запускаемые парные проверки](../../lib/styxrpc/examples/disvm/embedded-interface/README.ru.md)
[Выгрузка интерфейса для компиляции и чтения](../../lib/styxrpc/reference/fetch_interface.ru.md) · [Типы Limbo в AS2](../../compiler/as2/view/LIMBO-VALUES.ru.md)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_styxrpc_dis_info` | function | [include/flashvm/styxrpc_module.h:120](../include/flashvm/styxrpc_module.h#L120) |
<!-- source-links:end -->
