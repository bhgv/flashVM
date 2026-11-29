# Styxfield.publishrecords

[English](publishrecords.md) · [Живые группы](../STYX-NATIVE-GROUPS.ru.md) · [Объявление](../../module/styxfield.m) · [Реализация](../../limbo/styxfield_groups.b)

```limbo
publishrecords(prefix: string, writable: int, items: array of ref ADT): ref Group
```

Подключите `sys.m`, `styxnamed.m` и `styxfield.m`. Загрузите и инициализируйте Styxfield в парном пространстве имён. Хостовый компилятор Limbo выводит аксессоры из типа элементов по правилам [publishrecord](publishrecord.ru.md). При типе `pick` один массив может содержать разные варианты. Тег и активные поля определяются отдельно для каждой записи, отличной от nil.

| Аргумент | Назначение |
| --- | --- |
| `prefix` | Абсолютный префикс в существующем каталоге `.var` пары. Например, индекс 0 и поле `amount` дают `prefix-0-amount`. Полное имя должно укладываться в лимит узла. |
| `writable` | 0 для чтения или 1 для чтения и записи. |
| `items` | Нативный массив ссылок длиной до 64. Каждая отдельная запись публикует скаляры и элементы скалярных массивов. Элемент nil становится null. Повторяющиеся ссылки используют один Table. Массив nil даёт пустой Array. |

Группа один раз захватывает исходные ссылки. Переприсваивание элемента исходного массива сохраняет его прежнюю публикацию. Чтение и запись используют `rows[i].field` или `rows[i].items[j]`. Limbo открывает этот вид через [Styxnamed.project](../styx-named-api/project.ru.md). ActionScript получает Array с гибридными Table. Числовые слоты и строковые поля Table сохраняют разные пространства ключей.

Group владеет не более чем 64 живыми листьями в пределах доступных файлов сессии. Занятый путь, неверный тип или режим, отсутствующий предок массива и исчерпание квоты приводят к отказу. При ошибке выполнения снимаются все листья, созданные этим вызовом. Публикуйте и [закрывайте группу](group-close.ru.md) у одного владельца. Держите группу открытой до последнего удалённого обращения.

```limbo
Row: adt { amount: int; };
entry := ref Row(7);
items := array[] of {entry, entry};
group := fields->publishrecords("/mounted/demo.dis/.var/rows", 1, items);
port.sendvalue(group.message); # Индексы обращаются к одной исходной записи.
proof := port.recv();         # Читатель подтверждает последнюю запись.
group.close();
```

[Обычные записи](../../../lib/styxrpc/tests/flashvm/AGGREGATE.ru.md) · [Записи с разными вариантами](../../../lib/styxrpc/tests/flashvm/PICK-RECORD.ru.md)
