# Styxmodule.Held.description

[English](STYXMODULE-HELD-DESCRIPTION.md) · [Объявление](styxmodule.m#L11) · [Реализация](../limbo/styxmodule.b#L142) · [Обзор](../COMPILED-INTERFACES.ru.md)

## Синтаксис и параметры

```limbo
description: fn(held: self ref Held): array of byte;
```

Импортируйте `Held` из переменной с загруженным `Styxmodule`. Вызовите `held.description()` для действующей привязки из `bind`. Операция читает метаданные каталога этого поколения.

## Результат и время жизни

Возвращает необязательную копию и может ждать Styx. Nil или закрытая привязка вызывают исключение. Остальные условия совпадают с `Styxmodule.readinfo`. Байты сохраняются после `Held.close`. Операция заимствует привязку. Удерживайте её открытой до возврата.

## Пример

```limbo
Held: import loader;
held := loader->bind("/peer", "catalogue.dis");
info := held.description();
```

[См. также](STYXMODULE-READINFO.ru.md) · [Запускаемый пример](../../lib/styxrpc/examples/disvm/embedded-interface/README.ru.md)
