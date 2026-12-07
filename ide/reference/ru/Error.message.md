# Error.message

[English](../en/Error.message.md)

Читает или меняет пояснение к исключению. В FlashVM конструктор сохраняет переданное значение. Передавайте строку, если обработчик ожидает текст.

## Синтаксис

```actionscript
message:String
```

## Доступность

- Классический Flash Player 7–8 в диапазоне справочника AVM1.
- FlashVM поддерживает этот стандартный API в SWF версий 7–8. Самостоятельный плеер и плеер в связке с DisVM используют одну реализацию. Реализация появилась во FlashVM [0.9](../../../flashVM/doc/ERROR_CHECKPOINT.md).

## Пример

В примере используется конструктор классического AS2. Для запуска нужен компилятор, поддерживающий генерацию кода для оператора `new`.

```actionscript
var err = new Error("Missing configuration");
trace(err.message);
```

## См. также

[Error](Error.md) · [Error.toString](Error.toString.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Error.html#message)
