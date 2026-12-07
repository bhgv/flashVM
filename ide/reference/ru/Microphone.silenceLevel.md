# Microphone.silenceLevel

[English](../en/Microphone.silenceLevel.md)

Читает порог активности по шкале 0–100. По умолчанию 10.

## Синтаксис

```actionscript
silenceLevel:Number
```

## Доступность

- Классический Flash Player 6–8 в диапазоне справочника AVM1.
- FlashVM предоставляет в SWF 6–8 один явно разрешённый источник записи. Для публикации RTMP с рабочего стола нужны провайдер сеансов и разрешение устройства.

## Пример

Разрешите источник в приложении-хосте. Перечисление устройств и чтение свойств доступны без публикации потока.

```actionscript
var mic = Microphone.get();
if (mic) { trace(mic.silenceLevel); }
```

## См. также

[Microphone](Microphone.md) · [Microphone.setSilenceLevel](Microphone.setSilenceLevel.md) · [Microphone.activityLevel](Microphone.activityLevel.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_MICROPHONE.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Microphone.html#silenceLevel)
