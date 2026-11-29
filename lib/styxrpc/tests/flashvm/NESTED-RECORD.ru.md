# Публикация вложенных массивов и вариантных ссылок из Limbo

[English](NESTED-RECORD.md) · [publishrecord](../../../../disVM/runtime/styx-field-api/publishrecord.ru.md) · [publishrecords](../../../../disVM/runtime/styx-field-api/publishrecords.ru.md)

[Публикатор Limbo](nested-record_pair.b) объявляет `Board` со встроенным `Layout` и двумя полями `ref Choice`. В `Layout` поле `rows: array of ref Choice` хранит ссылки на вариантные записи. Вариант `Caption` содержит `text: string`. Вариант `Count` содержит `metrics: array of ref Metric`. Поле `Metric.value` — знаковое 64-битное `big`.

1. Тест подготавливает `/mounted/nested-record.dis/.var/`. Программа инициализирует Styxfield и Styxnamed, затем вызывает `publishrecord` с префиксом, режимом записи `1` и ссылкой на исходный Board. Компилятор строит аксессоры по типам. Для поля во вложенном массиве получается точный файл, например `board-layout.rows.2-metrics.0-value`.
2. После публикации Limbo заменяет массив, один его прежний элемент и ссылку `featured`. Опубликованная проекция удерживает исходные ссылки. Локальное [представление Table](../../../../disVM/runtime/styx-named-api/project.ru.md) меняет один Caption через первый путь и читает результат через второй. Элемент массива или самостоятельная вариантная ссылка со значением nil видны как `null`. Массив nil имеет длину ноль.
3. [Точка входа AS2](nested-record_pair.as) получает граф через `vfs.chan("/nested-record-rpc")`. [Редактор](nested-record_view.as) использует доступ по именам и точные объявления `Choice` и `Metric` для AS2 View. `tag` у Caption постоянный. `Choice.toTuple(rows[2])` выбирает `Count` и отдаёт живой Array метрик в позиции 1 после общего поля `id`. AS пишет в поле `big` десятичный String, сохраняя все биты. Limbo проверяет исходные поля.
4. После подтверждения публикатор закрывает группу, проверяет снятие вложенного файла и публикует ту же форму через корневой массив Board. Читатель проверяет внешние алиасы и подтверждает результат. Владелец закрывает вторую группу и порт.

Пример проверяет откат при промежуточном nil, при занятом вложенном пути и при превышении лимита позиций. При отдельном захвате того же нативного объекта запись в его поля всё равно меняет этот объект. Повторы в одном захваченном массиве используют один Table. Разные поля-массивы захватываются независимо.

```sh
ctest --test-dir <build> -R 'styxrpc-native-nested-record' --output-on-failure
```

Укажите параметры [сборки пары](../../README.ru.md). Четыре прогона используют интерпретатор и JIT DisVM через Unix-сокеты и TCP. При успехе программа печатает `PASS native nested-record RPC paired VMs`.

[AS2 View toTuple](../../../../compiler/as2/view/LIMBO-TO-TUPLE.ru.md) · [Предыдущий пример pick](PICK-RECORD.ru.md)
