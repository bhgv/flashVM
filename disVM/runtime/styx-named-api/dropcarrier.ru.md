# Styxnamed.dropcarrier

[English](dropcarrier.md) · [Объявление](../../module/styxnamed.m) · [Каналы](../STYX-NAMED-VALUES.ru.md) · [Реализация](../../limbo/styxnamed_carrier.b)

```limbo
dropcarrier(frame: array of byte)
```

Загрузите и инициализируйте Styxnamed. Передайте полный кадр, полученный через [packrecord](packrecord.ru.md) или [pack](pack.ru.md). Если кадр содержит жетон, функция сбрасывает его в реестре пары. Обычные записи не требуют освобождения. Повторный сброс допустим. Функция может выполнять I/O и вызывает исключение при неверном кадре или ошибке реестра.
