# Microphone.activityLevel

[English](../en/Microphone.activityLevel.md)

Читает пик блока после усиления по шкале 0–100. Значение −1 означает отсутствие замера записи.

## Синтаксис

```actionscript
activityLevel:Number
```

## Доступность

- Классический Flash Player 6–8 в диапазоне справочника AVM1.
- FlashVM предоставляет в SWF 6–8 один явно разрешённый источник записи. Для публикации RTMP с рабочего стола нужны провайдер сеансов и разрешение устройства.

## Пример

Разрешите источник в приложении-хосте. Перечисление устройств и чтение свойств доступны без публикации потока.

```actionscript
var mic = Microphone.get();
if (mic) { trace(mic.activityLevel); }
```

## См. также

[Microphone](Microphone.md) · [Microphone.silenceLevel](Microphone.silenceLevel.md) · [Microphone.setGain](Microphone.setGain.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_MICROPHONE.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Microphone.html#activityLevel)
