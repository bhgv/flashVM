# Async.wait

[English](../en/Async.wait.md)

Приостановить исполняемую задачу asinc до уведомления об изменении захваченных переменных.

## Синтаксис

```actionscript
Async.wait():Void
```

## Контракт

Аргументы отсутствуют. Одно пробуждение может соответствовать нескольким публикациям, поэтому проверьте условие снова. Владелец продолжает цикл событий. Отмена или конфликт захватов прерывают ожидание с ошибкой.

## Доступность

Расширение FlashVM · компилятор и планировщик AS2 asinc · DisVM необязательна

## Пример

```actionscript
var command = "";
var task = asinc {
    while (!command) {
        var changed = Async.wait();
    }
    return command;
};
command = "commit";
```

[Руководство](../../../flashVM/doc/ASINC_WAIT.ru.md)
