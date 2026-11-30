# Styxnamed.unpack

[English](unpack.md) · [Limbo](../../module/styxnamed.m) · [Implementation](../../limbo/styxnamed_carrier.b)

```limbo
unpack: fn(message: ref RecordMessage): ref RecordMessage;
```

Передайте `SRecord` или `SRecordData` с исходным тегом. Полный
кадр также можно передать как `array of byte`. Компилятор подставит
вариант `RecordMessage` по типу аргумента. Функция проверяет кадр,
погашает жетон при необходимости и возвращает тот же вариант
значения, что и обычный `recv`. Повреждённый кадр вызывает исключение.

```limbo
value := named->unpack(channel.recv(Styxnamed->RawRecords));
```

[Styxnamed.pack](pack.ru.md)
