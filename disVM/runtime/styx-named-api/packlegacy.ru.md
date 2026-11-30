# Styxnamed.packlegacy

[English](packlegacy.md) · [Объявление](../../module/styxnamed.m) · [Каналы](../STYX-NAMED-VALUES.ru.md) · [Реализация](../../limbo/styxnamed.b)

```limbo
packlegacy(message: ref Message): array of byte
```

Загрузите и инициализируйте Styxnamed. Кодирует типизированное сообщение, отличное от nil, как собственный массив для старого профиля, в том числе `vfs.refChannel(carrier, "legacy")`. Вызов может прочитать присоединённые ссылки. Сохраняйте публикации действующими до конца работы. Неверные данные и закрытые ссылки вызывают исключение.
