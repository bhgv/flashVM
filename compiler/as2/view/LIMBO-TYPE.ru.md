# limbo(type)

[English](LIMBO-TYPE.md) · [Руководство](LIMBO-VALUES.ru.md) · [ShapeLiteral](view.atg#L208) · [Генерация](emit_lim_types.inc)

## Синтаксис и параметры

```actionscript
limbo(type)
```

`type` — выражение типа Limbo. Поддерживаются примитивы, ранее объявленный ADT, `ref` с его именем, кортежи, `array of`, `list of` и `chan of`. Выражение разбирается при компиляции. Например, `limbo((int, string))` даёт `(is)`.

## Результат и время жизни

Выдаёт String с формой до 46 байт. Неизвестное имя или выход за пределы дают ошибку компиляции. Доступа к VFS нет. Перед отправкой значений транспортная операция проверяет формы своего профиля.

## Пример

```actionscript
limbo(list of (string, big))
```

[Парный пример с точными декларациями Limbo](../../../lib/styxrpc/tests/flashvm/limbo-types_calls.as)
