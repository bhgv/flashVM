# Microphone.gain

[English](../en/Microphone.gain.md)

Читает выбранное усиление. При нейтральном значении 50 амплитуда входных отсчётов сохраняется.

## Синтаксис

```actionscript
gain:Number
```

## Доступность

- Классический Flash Player 6–8 в диапазоне справочника AVM1.
- FlashVM предоставляет в SWF 6–8 один явно разрешённый источник записи. Для публикации RTMP с рабочего стола нужны провайдер сеансов и разрешение устройства.

## Пример

Разрешите источник в приложении-хосте. Перечисление устройств и чтение свойств доступны без публикации потока.

```actionscript
var mic = Microphone.get();
if (mic) { trace(mic.gain); }
```

## См. также

[Microphone](Microphone.md) · [Microphone.setGain](Microphone.setGain.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_MICROPHONE.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Microphone.html#gain)
