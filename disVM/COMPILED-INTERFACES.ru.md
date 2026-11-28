# Сборка и связывание Limbo по образу Dis

[English](COMPILED-INTERFACES.md) · [DisVM](README.ru.md) · [Полный пример](../lib/styxrpc/examples/disvm/embedded-interface/README.ru.md)

Хостовый 64-битный компилятор Limbo сохраняет открытый интерфейс реализуемого модуля. Один раз соберите провайдер из `.b` и `.m`, после чего распространяйте `catalogue.dis`. Клиентский компилятор того же поколения прочитает объявление из образа. Компилятор выполняет обычную проверку типов, а загрузчик Dis при связывании сверяет скомпилированные сигнатуры.

```limbo
include "catalogue.dis";

# Внутри функции
catalogue := load Catalogue "catalogue.dis";
if (catalogue != nil) {
    answer := catalogue->add(Catalogue->Step);
}
```

Имена `Catalogue`, `add` и `Step` взяты из [открытой декларации примера](../lib/styxrpc/examples/disvm/embedded-interface/catalogue.m). Этот же клиент может связать совместимый модуль по пути на смонтированном Styx. Для модулей, на которые ссылается интерфейс, компилятору требуются их декларации. Стандартные модули среды используют собственные декларации. Если интерфейс превышает предел формата или построен компилятором из нескольких блоков без одной исходной декларации, образ может не содержать описание. [Параметры компилятора](../tools/limbo-bootstrap/STYX-TYPE-TABLE.ru.md)

## Загрузка и чтение во время выполнения

| Операция | Интерфейс |
| --- | --- |
| Запустить или связать локальный образ | Обычный запуск процесса Dis или типизированный `load Catalogue path` |
| Прочитать описание локального экземпляра | [`Vfsnative.moduleinfo`](module/VFSNATIVE-MODULEINFO.ru.md) по точному `scalarloadanchor` |
| Связать нативную живую службу | [`Styxmodule.bind`](module/STYXMODULE-BIND.ru.md), затем `load Catalogue held.directory` |
| Связать опубликованный модуль устройства | Типизированный `load Catalogue path` по смонтированному каталогу, с необязательным [`Styxmodule.readinfo`](module/STYXMODULE-READINFO.ru.md) |
| Найти объявления в сохранённом описании | [`Vfsnative.moduledeclaration`](module/VFSNATIVE-MODULEDECLARATION.ru.md), [`Vfsnative.modulesymbol`](module/VFSNATIVE-MODULESYMBOL.ru.md) |

Загрузите [`Styxmodule`](module/styxmodule.m) и [инициализируйте](module/STYXMODULE-INIT.ru.md) его перед работой со смонтированными путями. Живая служба получает один относительный путь образа по fid запроса. [`Held.description`](module/STYXMODULE-HELD-DESCRIPTION.ru.md) копирует интерфейс точного поколения. Удерживайте запрос до конца последнего типизированного вызова. [`Held.close`](module/STYXMODULE-HELD-CLOSE.ru.md) освобождает поколение. Снимок остаётся доступен локально.

Декларация может содержать типы за пределами действующих профилей RPC. Их имена доступны для чтения. Для типизированного удалённого вызова нужны поддерживаемые типы и сигнатура, опубликованная провайдером. [Общий формат Styx и API C](../lib/styxrpc/DIS_INTERFACE.ru.md)

## Интерфейс из другой VM

Сохраните `.module-info` через [`styxrpc-fetch-interface`](../lib/styxrpc/reference/fetch_interface.ru.md) или через [`Styxmodule.readinfo`](module/STYXMODULE-READINFO.ru.md) в уже смонтированной сессии. Для чтения человеком команда выводит текст без `--binary`. Для компиляции сохраните блок через `--binary` и используйте `include "catalogue.module-info";`. Этот файл даёт компилятору имена констант, типы и сигнатуры, а `load Catalogue path` связывает реализацию по выбранному пути. [Пример с AS-провайдером](../lib/styxrpc/examples/disvm/embedded-interface/README.ru.md)
