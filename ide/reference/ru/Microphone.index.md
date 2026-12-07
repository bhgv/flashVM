# Microphone.index

[English](../en/Microphone.index.md)

Читает индекс разрешённого микрофона. Текущее разрешение хоста FlashVM занимает слот 0.

## Синтаксис

```actionscript
index:Number
```

## Доступность

- Классический Flash Player 6–8 в диапазоне справочника AVM1.
- FlashVM предоставляет в SWF 6–8 один явно разрешённый источник записи. Для публикации RTMP с рабочего стола нужны провайдер сеансов и разрешение устройства.

## Пример

Разрешите источник в приложении-хосте. Перечисление устройств и чтение свойств доступны без публикации потока.

```actionscript
var mic = Microphone.get();
if (mic) { trace(mic.index); }
```

## См. также

[Microphone](Microphone.md) · [Microphone.get](Microphone.get.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_MICROPHONE.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Microphone.html#index)
