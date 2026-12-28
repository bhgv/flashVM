# ByteArray.atomicCompareAndSwapIntAt

[English](AVM2_BYTE_ARRAY_ATOMIC_INT.md) · [Обзор CAS](AVM2_BYTE_ARRAY_ATOMIC.ru.md)

```actionscript
public function atomicCompareAndSwapIntAt(byteIndex:int, expectedValue:int, newValue:int):int
```

Модуль: `flash.utils.ByteArray`, FP11.5/SWF18+. `byteIndex` — неотрицательное
смещение в байтах, кратное четырём; все четыре байта должны существовать.
`expectedValue` и `newValue` — знаковые int32. FlashVM использует нативное
представление слова независимо от `endian`. Возвращает прежнее знаковое
слово; изменяет его только при совпадении с expectedValue. Курсор, настройки,
длина и другие байты неизменны. ArgumentError 2004 для отрицательного/
невыровненного смещения, RangeError 1506 за границей, ArgumentError 1063
при неверной арности. Старый вызывающий — ReferenceError 1069.
Для локальной памяти ожидания нет.

```actionscript
var b:ByteArray = new ByteArray();
b.length = 4;
trace(b.atomicCompareAndSwapIntAt(0, 0, -7)); // 0
trace(b.atomicCompareAndSwapIntAt(0, 0, 1));  // -7, без изменения
```

С 0.2767 операции общей памяти сериализуются [lock арены](AVM2_BYTE_ARRAY_SHAREABLE.ru.md).
См. [CAS длины](AVM2_BYTE_ARRAY_ATOMIC_LENGTH.ru.md) и
[реализацию](../src/avm2/byte_array_atomic.cpp).
