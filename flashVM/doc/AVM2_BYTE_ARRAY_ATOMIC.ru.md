# Compare-and-swap ByteArray (FP11.5): локальная и общая память

[English](AVM2_BYTE_ARRAY_ATOMIC.md) · [Синхронизация Worker](AVM2_STANDARD_SYNC.ru.md) · [Сжатие ByteArray](AVM2_BYTE_ARRAY_COMPRESSION.ru.md) · [Роадмап R23](SWF13_3D_ROADMAP.ru.md)

Версия 0.2766 вводит два метода CAS класса `flash.utils.ByteArray` для
**исключительно локальной памяти владельца**. Оба возвращают прежнее
значение независимо от результата сравнения. FlashVM приводит все
аргументы к AS3 `int` в активном кадре вызывающего до чтения буфера; указатель
на память не сохраняется через гостевые преобразования.

| Метод | Назначение |
|---|---|
| [atomicCompareAndSwapIntAt](AVM2_BYTE_ARRAY_ATOMIC_INT.ru.md) | Сравнить и при совпадении заменить знаковое 32-битное слово в нативном представлении |
| [atomicCompareAndSwapLength](AVM2_BYTE_ARRAY_ATOMIC_LENGTH.ru.md) | Сравнить длину и при совпадении изменить размер с учётом лимитов памяти и domainMemory |

Оба метода требуют FP11.5 (SWF18+) в **вызывающем** домене, а не домене
создания ByteArray или захваченного метода. Трейты фиксированные,
неперечисляемые. Старые вызывающие не могут прочитать или вызвать метод;
рефлексия его не видит. Операция со словом использует нативное представление
int32 платформы, а не свойство потока `endian`. Обновление длины проходит через
существующий ограниченный механизм выделения и учёта работы с сохранением
минимума активной подписки domainMemory. При несовпадении байты и курсор
не изменяются.

```actionscript
import flash.utils.ByteArray;
var bytes:ByteArray = new ByteArray();
bytes.length = 4;
var prior:int = bytes.atomicCompareAndSwapIntAt(0, 0, 7); // 0
trace(prior, bytes.atomicCompareAndSwapIntAt(0, 0, 5)); // 0 7
trace(bytes.atomicCompareAndSwapLength(4, 8), bytes.length); // 4 8
```

## Общая память с 0.2767

Оба метода используют lock нативной арены при shareable=true; локальные операции не изменились. Прямой транспорт Worker сохраняет общую память. См. [shareable](AVM2_BYTE_ARRAY_SHAREABLE.ru.md): объём реализации, лимиты и оставшиеся потребители. Историческая и межплатформенная приёмка открыты.

## Проверка

Запустите `flashvm_tests_avm2_byte_array_atomic` в нативной сборке тестов.
Собственные SWF17/18 проверяют знаковое приведение и нативное представление
при обоих endian, точные возвращаемые значения, несовпадение, выравнивание,
выход за границу, неверную арность, рост/обнуление, уменьшение/курсор,
откат по лимиту, активную domainMemory, рефлексию, старые записи и захваченные
вызовы. Проверены Linux x86-64, интерпретатор и нативный JIT. Историческая
эквивалентность ошибок Adobe и физические платформы открыты.

[Реализация](../src/avm2/byte_array_atomic.cpp) ·
[ABC-тест](../tests/avm2_byte_array_atomic.cpp) ·
[Справка AS3 Adobe](https://docs.ruffle.rs/en_US/FlashPlatform/reference/actionscript/3/flash/utils/ByteArray.html) ·
[Нативный код AVMPlus](https://github.com/adobe-flash/avmplus/blob/master/core/ByteArrayGlue.cpp).
