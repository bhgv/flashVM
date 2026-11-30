# Styxnamed.unpacklegacy

[English](unpacklegacy.md) · [Объявление](../../module/styxnamed.m) · [Каналы](../STYX-NAMED-VALUES.ru.md) · [Реализация](../../limbo/styxnamed.b)

```limbo
unpacklegacy(frame: array of byte): ref Message
```

Загрузите и инициализируйте Styxnamed. Разбирает один кадр прежнего профиля и возвращает собственный Message. Вызов может присоединять ссылки. Закройте самостоятельные аренды после использования. Неверные кадры, закрытые и чужие ссылки вызывают исключение.
