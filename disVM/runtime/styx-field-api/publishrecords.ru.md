# Styxfield.publishrecords

[English](publishrecords.md) · [Живые группы](../STYX-NATIVE-GROUPS.ru.md) · [Объявление](../../module/styxfield.m) · [Реализация](../../limbo/styxfield_groups.b)

```limbo
publishrecords(prefix: string, writable: int, items: array of ref ADT): ref Group
publishrecords(prefix: string, writable: int, items: array of ADT): ref Group
```

Подключите `sys.m`, `styxnamed.m` и `styxfield.m`. Загрузите и инициализируйте Styxfield в парном пространстве имён. Хостовый компилятор Limbo выводит аксессоры из типа элементов по правилам [publishrecord](publishrecord.ru.md). При типе `pick` один массив может содержать разные варианты. Тег и активные поля определяются отдельно для каждой записи, отличной от nil.

| Аргумент | Назначение |
| --- | --- |
| `prefix` | Абсолютный префикс в существующем каталоге `.var` пары. Например, индекс 0 и поле `amount` дают `prefix-0-amount`. Полное имя должно укладываться в лимит узла. |
| `writable` | 0 для чтения или 1 для чтения и записи. |
| `items` | Нативный массив ссылок или встроенных ADT длиной до 64. Массив nil даёт пустой Array. В массиве ссылок элемент nil становится null, а повторы используют один Table. У встроенных строк свой Table на каждую позицию. |

Выражение `items` вычисляется один раз. Для массива ссылок публикуются исходные ссылки на строки. Для массива встроенных записей захватываются буфер и индекс каждой строки. После записи новой встроенной строки в тот же индекс её скаляры видны через прежний Table. Каждый вложенный массив отдельно захватывается при публикации. В Limbo живые поля доступны через [Styxnamed.project](../styx-named-api/project.ru.md). В ActionScript используются пути вида `rows[i].records[j].field`.

Группа владеет не более чем 64 живыми листьями в пределах доступных файлов сессии. Всего допускается 64 захваченные позиции записей по корневому массиву, вложенным массивам и вариантным ссылкам. Занятый путь, неверный тип или режим, отсутствующий предок массива и исчерпание квоты приводят к отказу. При ошибке выполнения снимаются все листья, созданные этим вызовом. Публикуйте и [закрывайте группу](group-close.ru.md) у одного владельца. Держите группу открытой до последнего удалённого обращения.

```limbo
Row: adt { amount: int; };
entry := ref Row(7);
items := array[] of {entry, entry};
group := fields->publishrecords("/mounted/demo.dis/.var/rows", 1, items);
port.send(ref RecordMessage.Typed(group.message)); # Индексы обращаются к одной исходной записи.
proof := port.recv();         # Читатель подтверждает последнюю запись.
group.close();
```

[Пример встроенных строк](../../../lib/styxrpc/tests/flashvm/INLINE-RECORD.ru.md) · [Массивы ссылок](../../../lib/styxrpc/tests/flashvm/NESTED-RECORD.ru.md)
