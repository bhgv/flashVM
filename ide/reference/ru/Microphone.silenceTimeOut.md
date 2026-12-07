# Microphone.silenceTimeOut

[English](../en/Microphone.silenceTimeOut.md)

Читает длительность тишины в миллисекундах для признания источника неактивным. По умолчанию 2000 мс.

## Синтаксис

```actionscript
silenceTimeOut:Number
```

## Доступность

- Классический Flash Player 6–8 в диапазоне справочника AVM1.
- FlashVM предоставляет в SWF 6–8 один явно разрешённый источник записи. Для публикации RTMP с рабочего стола нужны провайдер сеансов и разрешение устройства.

## Пример

Разрешите источник в приложении-хосте. Перечисление устройств и чтение свойств доступны без публикации потока.

```actionscript
var mic = Microphone.get();
if (mic) { trace(mic.silenceTimeOut); }
```

## См. также

[Microphone](Microphone.md) · [Microphone.setSilenceLevel](Microphone.setSilenceLevel.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_MICROPHONE.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Microphone.html#silenceTimeOut)
