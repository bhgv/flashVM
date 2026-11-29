# Живые записи и смешанные графы в типизированном RPC

[English](AGGREGATE.md) · [Нативные группы](../../../../disVM/runtime/STYX-NATIVE-GROUPS.ru.md) · [vfs.refChannel](../../../../flashVM/doc/STYX_RPC_REF_CHANNEL.ru.md)

[Публикатор Limbo](aggregate_pair.b) объявляет `Model` с полями `count: int`, `total: big` и `label: string`. Он публикует экземпляр целиком через `publishrecord` и три исходных скалярных массива. Limbo меняет `label` до чтения в ActionScript. Тест резервирует конфликтующий путь для позднего индекса и проверяет, что неудачная групповая публикация снимает ранее созданный экспорт.

[Программа AS2 View](aggregate_pair.as) получает группы через именованный порт. Запись в `row.count` и по индексам меняет хранилище Limbo. Она собирает типизированный Object `Packet`, в котором есть копия String и вложенные живые ссылки `ref row.total` и `ref text[1]`. Поле `loop` указывает на тот же Object. `vfs.refChannel` кодирует граф и помещает байты в исходный типизированный канал.

[Нативный модуль Relay](aggregate_library.b) экспортирует следующий вызов.

```limbo
turn: fn(input: chan of array of byte): chan of array of byte;
```

`Styxnamed.unpack` присоединяет две точные ссылки. Relay увеличивает исходное 64-битное значение и меняет исходную строку через нативные аксессоры. В ответе идут тот же смешанный граф и отдельный граф по значению. Relay явно строит второй граф из двух нативных вариантов `Branch` с циклическим полем `next`. Функция `project` показывает, какие данные каждой ветви попадают в переносимый Object.

ActionScript проверяет общую ссылку через `echo.loop.title` и цикл через `cycle.next.next.label`. Limbo проверяет исходный ADT, индексы, точные десятичные значения и снятие публикаций. Если все проверки успешны, он печатает `PASS native aggregate RPC paired VMs`.

В сборке StyxRPC с включёнными парными тестами выполните `ctest --test-dir <build> -R 'styxrpc-native-aggregate' --output-on-failure`. [Программа запуска и параметры](mixed_pair.py) покрывают интерпретатор, JIT, Unix-сокеты и TCP.
