# ByteArray.atomicCompareAndSwapLength

[Атомарная операция](../src/avm2/byte_array_atomic.cpp) сверяет старую длину в байтах с пределом знакового 32-битного числа до приведения типа. На LLP64 и LP64 предел равен 2 147 483 647. [Тест CAS](../tests/avm2_byte_array_atomic.cpp) проверяет отказ с сохранением позиции и содержимого. [Общие константы](../src/core/numeric_constants.h) сохраняют границы операндов и смещений AMD64 при разной ширине long. [Длина разреженного массива](../src/styxrpc/session_sparse.cpp) ограничена знаковым максимумом. Для [ёмкости канала](../src/styxrpc/session_private_methods.inc) доступен полный беззнаковый диапазон.

[English](AVM2_BYTE_ARRAY_ATOMIC_LENGTH.md) · [Обзор CAS](AVM2_BYTE_ARRAY_ATOMIC.ru.md)

```actionscript
public function atomicCompareAndSwapLength(expectedLength:int, newLength:int):int
```

Модуль: `flash.utils.ByteArray`, FP11.5/SWF18+. Аргументы длины — знаковые
int в байтах. Возвращает прежнюю длину; при равенстве expectedLength
изменяет размер до newLength. Несовпадение не выделяет память и не меняет
курсор. Отрицательная newLength при совпадении либо прежний размер
выше INT32_MAX вызывают RangeError 1506. Рост обнуляет новые байты;
уменьшение удаляет хвост. Курсор ограничивается новой длиной, как в
установщике length FlashVM. Активная подписка domainMemory запрещает
уменьшение ниже её минимума. Ошибка лимита памяти/работы оставляет
данные и курсор неизменными. Неверная арность — ArgumentError 1063;
старый вызывающий — ReferenceError 1069. Локальная операция не ждёт
других worker.

```actionscript
var b:ByteArray = new ByteArray();
trace(b.atomicCompareAndSwapLength(0, 8)); // 0
trace(b.atomicCompareAndSwapLength(0, 2)); // 8 (несовпадение)
trace(b.length); // 8
```

С 0.2767 общая память использует [lock арены и общий лимит](AVM2_BYTE_ARRAY_SHAREABLE.ru.md). См.
[CAS слова](AVM2_BYTE_ARRAY_ATOMIC_INT.ru.md) и
[реализацию](../src/avm2/byte_array_atomic.cpp).
