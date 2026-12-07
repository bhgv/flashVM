# Error.name

[English](../en/Error.name.md)

Читает или меняет категорию ошибки. Имя, унаследованное от прототипа Error, равно Error.

## Синтаксис

```actionscript
name:String
```

## Доступность

- Классический Flash Player 7–8 в диапазоне справочника AVM1.
- FlashVM поддерживает этот стандартный API в SWF версий 7–8. Самостоятельный плеер и плеер в связке с DisVM используют одну реализацию. Реализация появилась во FlashVM [0.9](../../../flashVM/doc/ERROR_CHECKPOINT.md).

## Пример

В примере используется конструктор классического AS2. Для запуска нужен компилятор, поддерживающий генерацию кода для оператора `new`.

```actionscript
var err = new Error("Invalid width");
err.name = "LayoutError";
trace(err.name);
```

## См. также

[Error](Error.md) · [Error.message](Error.message.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Error.html#name)
