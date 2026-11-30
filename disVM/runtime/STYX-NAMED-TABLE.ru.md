# Доступ к общей ячейке как к таблице в Limbo

[English](STYX-NAMED-TABLE.md) · [Именованные значения](STYX-NAMED-VALUES.ru.md) · [Пути AS и Limbo](../../flashVM/doc/STYX_RPC_NAMED_PATH_REFS.ru.md) · [Целые гибридные таблицы в AS](../../flashVM/doc/STYX_RPC_NAMED_MEMBERS.ru.md)

`Styxnamed->Table` даёт доступ к общему графу, чьи поля известны во время
выполнения. Хостовый компилятор Limbo понимает `cell.items` как выбор
строкового ключа, а `cell[index]` сохраняет тип ключа. Полученный путь
удерживает ячейку и разрешается по её текущему значению. В одном графе
могут лежать обычные Array, Object и гибридные таблицы.

## Использование

Загрузите и инициализируйте `Styxnamed`. Импортируйте `Cell` и `Table`
из загруженной переменной. В примере `root` — открытая ссылка `ref Cell`,
например из `Message.Shared` именованного канала.

```limbo
Cell, Table: import named; # named — загруженный модуль Styxnamed.

cell := root.view();      # Получить свою аренду общего графа.
root.close();             # cell и его дочерние пути сохраняют аренду.
n: int;
n = cell["items"][2];     # Прочитать значение по объявленному типу n.
cell.items[2] = 99;       # Записать тот же элемент. Другая ВМ увидит 99.
entry := cell.items[2];   # Сохранить живой путь для повторного чтения.
current := int entry;     # Прочитать текущее число как точный Int32.
cell.close();             # Закрыть общую аренду cell и entry.
```

`real entry` и `string entry` читают соответствующие скаляры. Когда тип
заранее неизвестен, `entry.val()` выдаёт собственное значение или
снимок выбранного поддерева. `entry.putval(value)` принимает значение
с тегом, в том числе переносимый граф. Прямое присваивание выбранному
элементу принимает `int`, `real`, `string` или другой путь Table.
Источник в той же ячейке добавляет ребро к выбранному узлу и может
сохранить общие ссылки и циклы. Источник в другой ячейке даёт копию.

## Передача живой ссылки

Выражение `ref cell.items[2]` открывает независимую аренду `ref Cell`
на этот путь. Явная форма — `cell.items[2].capture()`. Выражения ключей
вычисляются один раз. Затем сохранённые ключи применяются к текущему
значению корня. Полученная ссылка остаётся действующей после закрытия Table.

```limbo
# Cell, Table и Message импортированы из загруженного модуля Styxnamed.
numeric := ref cell.items[2];           # Захватить числовой индекс 2.
textual := cell.items["2"].capture();   # Захватить строковый ключ "2".
port.send(ref RecordMessage.Typed(ref Message.Shared(numeric)));
port.send(ref RecordMessage.Typed(ref Message.Shared(textual)));
numeric.close();
textual.close();
```

В примере `items` содержит гибридную таблицу. Два ключа выбирают разные
записи в обеих ВМ. Чтобы передать снимок, упакуйте
`cell.items[2].val()` в `Message.Data`. У принятой `Cell` вызовы
`getval()`, `setval()`, `view()` и `payload()` сохраняют типы
ключей. [Table.capture](styx-named-api/table_capture.ru.md)

## Ключи

| Контейнер | Правила ключей |
| --- | --- |
| Гибридная таблица FVMG | Целые выбирают числовые записи, строки — именованные. `cell[2]` и `cell["2"]` различаются. |
| Обычный Array | Каноническая десятичная строка и целое выбирают один элемент. Можно читать `length` и расширять Array записью допустимого индекса. |
| Обычный Object | Выбираются собственные данные. Каноническое десятичное имя обращается к числовой записи. |

Числовые ключи принимают `int` и `big` от 0 до 4 294 967 294.
Для записи Array допустимы значения от 0 до 2 147 483 646.
Отсутствующий конечный член даёт значение с тегом Undefinedval.
Приведение такого значения к скаляру даёт исключение. Отсутствующий
промежуточный контейнер даёт исключение при обходе. Если имя совпадает
с членом ADT, используйте квадратные скобки. Глубина пути до 32, включая
унаследованные ключи исходной Cell.

## Запись и время жизни

Для чтения выбирается один текущий кадр. Для записи меняется переносимый
граф собственных данных и проверяется ревизия корня. При подтверждённом
конфликте допускается до восьми попыток. При сбое после отправки исход
может быть неизвестен. Прочитайте значение перед решением о повторе.
Предел кадра с тегом — 65 536 байт. При пересборке Limbo сохраняются
переносимые собственные данные. Прототипы, колбэки и другие метаданные
конкретной ВМ за пределами этой модели.

Все дочерние пути одного `view()` делят fid. Выполняйте их операции
последовательно. Два вызова `view()` выдают отдельные fid.
[Дескриптор протокола](../../lib/styxrpc/reference/named_cell.ru.md)
сохраняет типы ключей. [Cell.at](styx-named-api/at.ru.md) может добавить
строковые ключи с приведением канонической десятичной записи в индекс.
Типы ключей унаследованной части пути сохраняются.

## Парный пример

[Проверка гибридной таблицы](../../lib/styxrpc/tests/flashvm/named_table_view.b)
показывает разные типы ключей, разреженный рост и общие связи.
[Обмен AS и Limbo](../../lib/styxrpc/tests/flashvm/named_path_refs.b)
меняет значение через синтаксис Limbo и проверяет его в FlashVM.
В примере типизированного обмена [Limbo захватывает и сверяет пути](../../lib/styxrpc/tests/flashvm/named_typed_paths.b),
а [AS пишет по ссылкам и пересылает их обратно](../../lib/styxrpc/tests/flashvm/named_typed_paths.as).

Тест собирает вложенный граф через [Styxvalue.Node и DataGraph](../module/styxvalue.m#L43).
Вызовы [Styxnamed.Port.send и recv](../module/styxnamed.m)
с [Message.Mixed и Field.Shared](../module/styxnamed.m#L14) передают обе ссылки
одним пакетом. FlashVM меняет числовую и строковую записи и пересылает обе
ссылки. Limbo проверяет пути, копию Array и замену корневой привязки в AS.

Используйте [команду парного теста](STYX-CHANNEL.md#acceptance)
с `--named`, при необходимости `--tcp` или `--jit`.
Маркер успеха — `PASS native named RPC paired VMs`.

Для локального Table можно защитить отдельный ключ или весь контейнер. Защита неглубокая и сохраняется в переносимом снимке. [Table.lock](styx-named-api/table_lock.ru.md) · [Table.seal](styx-named-api/table_seal.ru.md) · [Table.delete](styx-named-api/table_delete.ru.md)

## Справочник

[`Cell.view`](styx-named-api/view.ru.md) · [`Table.selectname`](styx-named-api/table_selectname.ru.md) · [`Table.selectindex`](styx-named-api/table_selectindex.ru.md) · [`Table.selectbig`](styx-named-api/table_selectbig.ru.md) · [`Table.capture`](styx-named-api/table_capture.ru.md) · [`Table.val`](styx-named-api/table_val.ru.md) · [`Table.putval`](styx-named-api/table_putval.ru.md) · [`Table.asint`](styx-named-api/table_asint.ru.md) · [`Table.asreal`](styx-named-api/table_asreal.ru.md) · [`Table.asstring`](styx-named-api/table_asstring.ru.md) · [`Table.putint`](styx-named-api/table_putint.ru.md) · [`Table.putreal`](styx-named-api/table_putreal.ru.md) · [`Table.putstring`](styx-named-api/table_putstring.ru.md) · [`Table.puttable`](styx-named-api/table_puttable.ru.md) · [`Table.close`](styx-named-api/table_close.ru.md)
