# Публикация нативной записи Limbo с pick

[English](PICK-RECORD.md) · [Styxfield.publishrecord](../../../../disVM/runtime/styx-field-api/publishrecord.ru.md) · [Styxfield.publishrecords](../../../../disVM/runtime/styx-field-api/publishrecords.ru.md) · [AS2 View toTuple](../../../../compiler/as2/view/LIMBO-TO-TUPLE.ru.md)

[Приложение Limbo](pick-record_pair.b) объявляет ADT и владеет его экземплярами.

```limbo
Choice: adt {
    id: int;
    pick {
    Title or Caption =>
        text: string;
        marks: array of int;
    Count =>
        amount: big;
    Empty =>
    }
};
```

У `Title` и `Caption` общая раскладка, но собственные имена. У `Count` другой набор полей. У `Empty` есть только общее поле `id`.

1. Тест создаёт `/mounted/pick-record.dis/.var/`. Программа Limbo инициализирует Styxfield и Styxnamed, создаёт `Caption` и передаёт ссылку с выведенным типом варианта в `publishrecord`. Аксессоры, подставленные компилятором, резервируют общие поля и поля активного варианта. Группа отправляет форму Table и точные живые ссылки через `/pick-record-rpc`.
2. [Точка входа AS2](pick-record_pair.as) читает сообщение через `port.recv()`. [Пример одиночной записи](pick-record_single.as) объявляет те же поля в AS2 View. Теги с общей раскладкой здесь объявляются по отдельности. `Choice.toTuple(original)` читает точный тег `Caption` и даёт Array `[7, "native", marks]`. В `marks[0]` лежит 12. Пример также создаёт локальный `Title` и получает его кортеж без объявления типа переменной. Неизвестный тег `caption` в нижнем регистре даёт `undefined`. Попытки заменить и удалить `original.tag` оставляют исходный вариант. `delete` возвращает `false`.
3. После подтверждения Limbo закрывает первую группу и публикует Array с двумя ссылками на один `Caption`, отдельным `Count`, слотом nil и `Empty`. Он проверяет, что для `Caption` отсутствует экспорт неактивного поля `amount`, и меняет общее поле через один из индексов в локальной [проекции Table](../../../../disVM/runtime/styx-named-api/project.ru.md).
4. [Пример массива в AS2](pick-record_rows.as) присваивает `rows[0].id = 19`, `rows[2].text = "flash"` и `rows[2].marks[0] = 27`. Оба индекса обращаются к одному объекту Limbo. Для `rows[1].amount` он пишет десятичный String `"9007199254740993"`, чтобы сохранить все 64 бита. Nil виден как `null`, а кортеж `Empty` содержит только `id`.
5. Limbo проверяет исходные объекты через `pick`, закрывает группу, проверяет снятие живого индекса и закрывает порт. Программа печатает `PASS native pick-record RPC paired VMs`. StyxRPC использует тот же формат Table и ссылок, что и для обычных групп. Если путь публикации занят, вызов выдаёт исключение и снимает публикации, которые успела создать новая группа.

Укажите пути к собранному DisVM, плееру FlashVM и компиляторам при настройке тестов StyxRPC. Зарегистрированные проверки запускаются в интерпретаторе и JIT через Unix-сокеты и TCP.

```sh
ctest --test-dir <build> -R 'styxrpc-native-pick-record' --output-on-failure
```

[Настройка сборки пары](../../README.ru.md) · [Запуск теста](mixed_pair.py) · [Пример обычных записей и рекурсивного значения](AGGREGATE.ru.md)
