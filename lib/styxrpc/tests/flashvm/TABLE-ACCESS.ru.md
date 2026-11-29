# Защищённые слоты Table между FlashVM и DisVM

[English](TABLE-ACCESS.md) · [Литерал AS2](../../../../compiler/as2/view/TABLE-LITERAL.ru.md) · [Table в Limbo](../../../../disVM/runtime/STYX-NAMED-TABLE.ru.md) · [Атрибуты протокола](../../reference/table_access.ru.md)

[Точка входа AS2](table-access_pair.as) открывает `/table-access-rpc`, отправляет Table по значению и читает два ответа. [Исходный пример AS2](table-access_source.as) использует строковый ключ `"2"` и числовой `2`. В первом задано постоянное значение `null`, второй допускает запись. Постоянный числовой индекс 3 оставляет строковый ключ `"3"` независимым.

1. AS пытается заменить и удалить защищённые слоты и удаляет один изменяемый ключ. Внутри `readonly Table` он меняет элемент вложенного Array.
2. [Приложение Limbo](table-access_pair.b) читает снимок и открывает представление доступной для записи ячейки Cell с этим графом. Запись через второй путь к тому же Table учитывает ту же защиту. Limbo меняет числовой `2` и вложенный Array, отправляет изменённый снимок и закрывает обе аренды.
3. Limbo создаёт собственный Table. Он вызывает [Table.lock](../../../../disVM/runtime/styx-named-api/table_lock.ru.md) на `label`, удаляет временный ключ и вызывает [Table.seal](../../../../disVM/runtime/styx-named-api/table_seal.ru.md) на корне. После отправки Limbo закрывает локальное представление.
4. [Читатель AS2](table-access_returned.as) проверяет оба графа, записывает доступные ключи и пытается заменить или удалить защищённые слоты. Он отправляет строку с результатом и закрывает свой конец канала. Limbo проверяет точные результаты и печатает `PASS native table-access RPC paired VMs`.

[Пример с pick](PICK-RECORD.ru.md) показывает такую же защиту живого `tag`. У нативной записи остаются доступными для записи обычные поля варианта.

```sh
ctest --test-dir <build> -R 'styxrpc-native-(table-access|pick-record)' --output-on-failure
```

В [сборке парных тестов](../../README.ru.md) укажите DisVM, FlashVM, AS2 View, FIR и линкер SWF. Тесты запускаются в интерпретаторе и JIT через Unix-сокеты и TCP.
