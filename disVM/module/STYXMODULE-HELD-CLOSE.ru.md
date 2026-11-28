# Styxmodule.Held.close

[English](STYXMODULE-HELD-CLOSE.md) · [Объявление](styxmodule.m#L10) · [Реализация](../limbo/styxmodule.b#L152) · [Обзор](../COMPILED-INTERFACES.ru.md)

## Синтаксис и параметры

```limbo
close: fn(held: self ref Held);
```

Импортируйте `Held` из переменной с загруженным `Styxmodule`. Вызовите `held.close()` у ссылки из `bind` после последнего типизированного вызова. Метод освобождает FD запроса и очищает путь поколения.

## Результат и время жизни

Результата нет. Повторное закрытие оставляет привязку закрытой. Освобождение последней ссылки на запрос завершает удалённое поколение. Храните запрос внутри `Held` и завершите вызовы и чтение перед закрытием. Уже скопированные описания существуют независимо.

## Пример

```limbo
Held: import loader;
catalogue = nil;
held.close();
```

[См. также](STYXMODULE-HELD-DESCRIPTION.ru.md) · [Запускаемый пример](../../lib/styxrpc/examples/disvm/embedded-interface/README.ru.md)
