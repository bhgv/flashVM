# Array.reverse

[English](../en/Array.reverse.md)

Развернуть порядок элементов массива на месте.

## Синтаксис

```actionscript
values.reverse():Void
```

## Результат и ошибки

В классической сигнатуре результат — `Void`. FlashVM после успешного разворота возвращает получателя. В переносимом коде AS2 используйте изменённый массив. Загруженный профиль обрабатывает собственные данные и атрибуты свойств. При ошибке во время изменения часть элементов могла уже переместиться.

## Доступность

Классический Flash Player с версии 5 в диапазоне справочника AS2 по версию 8. Доступно в библиотеке AVM1 FlashVM. DisVM необязательна.

## Пример

Выводит `30,20,10`.

```actionscript
var values = [10, 20, 30];
values.reverse();
trace(values.join());
```

[Array.sort](Array.sort.md) · [Array](Array.md) · [Руководство по реализации](../../../flashVM/doc/ARRAY_LEGACY_REVERSE.md) · [Реализация](../../../flashVM/src/standard/array_generic.cpp) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/Array.html#reverse%28%29)
