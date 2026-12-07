# Error

[English](../en/Error.md)

Создаёт объект ошибки с сообщением. Передайте его в throw и прочитайте в обработчике catch.

## Синтаксис

```actionscript
Error([message:String])
```

## Параметры

- `message` — Необязательный текст ошибки. Если опущен, используется значение из прототипа.

## Доступность

- Классический Flash Player 7–8 в диапазоне справочника AVM1.
- FlashVM поддерживает этот стандартный API в SWF версий 7–8. Самостоятельный плеер и плеер в связке с DisVM используют одну реализацию. Реализация появилась во FlashVM [0.9](../../../flashVM/doc/ERROR_CHECKPOINT.md).

## Пример

В примере используется конструктор классического AS2. Для запуска нужен компилятор, поддерживающий генерацию кода для оператора `new`.

```actionscript
try {
    throw new Error("Missing configuration");
} catch (err) {
    trace(err.message);
}
```

## См. также

[Error.message](Error.message.md) · [Error.name](Error.name.md) · [Error.toString](Error.toString.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Error.html)
