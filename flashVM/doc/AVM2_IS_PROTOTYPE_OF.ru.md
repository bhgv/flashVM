# Object.prototype.isPrototypeOf в AS3

[English](AVM2_IS_PROTOTYPE_OF.md) · [Наследование AS3](AVM2_INHERITANCE.ru.md)

```actionscript
prototype.isPrototypeOf(candidate):Boolean
```

Получатель вызова задаёт объект для поиска в цепочке прототипов.
Необязательный параметр `candidate` принимает любое значение AS3 и по
умолчанию равен `undefined`. Метод возвращает `true`, если получатель
входит в цепочку прототипов кандидата. Если получатель и кандидат
совпадают или кандидат равен `null` либо `undefined`, результат `false`.
`Object.prototype` также входит в цепочку ненулевых примитивных значений.
При передаче нескольких аргументов возникает `ArgumentError` #1063.

Метод выполняется синхронно и сохраняет состояние получателя и кандидата.
В AVM2 версии v0.2197 доступны нативные связи прототипов, Array, XML,
XMLList и цепочки прототипов авторских классов. Повторное чтение `prototype`
одного авторского класса возвращает тот же объект. Оба режима FlashVM
используют общую реализацию проверки.
[Вызов метода](../src/avm2/object_properties.cpp) · [Поиск в цепочке](../src/avm2/native_prototypes.cpp)

## Пример

Поместите эти строки в конструктор класса документа AS3 и запустите фильм.
Первый вызов находит `Array.prototype` в цепочке массива. Второй возвращает
`false`, поскольку пустой объект наследует напрямую от `Object.prototype`.

```actionscript
var arrayPrototype:* = Array.prototype;
trace(arrayPrototype.isPrototypeOf([3]));
trace(arrayPrototype.isPrototypeOf({}));
```

[Исходник фильма](../tests/fixtures/avm2/demo/PrototypeMembershipMovie.as) · [Трасса Adobe](../tests/fixtures/avm2/demo/prototype-membership.txt)
