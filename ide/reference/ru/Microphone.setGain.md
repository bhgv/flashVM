# Microphone.setGain

[English](../en/Microphone.setGain.md)

Задаёт усиление до ограничения отсчётов диапазоном знакового 16-битного PCM.

## Синтаксис

```actionscript
setGain(gain:Number):Void
```

## Параметры

- `gain` — Уровень по шкале 0–100. Нейтральная точка — 50.

## Доступность

- Классический Flash Player 6–8 в диапазоне справочника AVM1.
- FlashVM предоставляет в SWF 6–8 один явно разрешённый источник записи. Для публикации RTMP с рабочего стола нужны провайдер сеансов и разрешение устройства.

## Пример

Разрешите источник в приложении-хосте. Перечисление устройств и чтение свойств доступны без публикации потока.

```actionscript
var mic = Microphone.get();
if (mic) { mic.setGain(50); trace(mic.gain); }
```

## См. также

[Microphone](Microphone.md) · [Microphone.gain](Microphone.gain.md) · [Microphone.activityLevel](Microphone.activityLevel.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_MICROPHONE.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Microphone.html#setGain%28%29)
