# Microphone.setRate

[English](../en/Microphone.setRate.md)

Запрашивает частоту дискретизации PCM кодом в килогерцах. FlashVM выбирает поддерживаемую FLV частоту.

## Синтаксис

```actionscript
setRate(rate:Number):Void
```

## Параметры

- `rate` — Запрос в килогерцах. Используйте коды 5, 11, 22 или 44. Запрос 8 выбирает 11,025 кГц.

## Доступность

- Классический Flash Player 6–8 в диапазоне справочника AVM1.
- FlashVM предоставляет в SWF 6–8 один явно разрешённый источник записи. Для публикации RTMP с рабочего стола нужны провайдер сеансов и разрешение устройства.

## Пример

Разрешите источник в приложении-хосте. Перечисление устройств и чтение свойств доступны без публикации потока.

```actionscript
var mic = Microphone.get();
if (mic) { mic.setRate(22); trace(mic.rate); }
```

## См. также

[Microphone](Microphone.md) · [Microphone.rate](Microphone.rate.md) · [NetStream.attachAudio](NetStream.attachAudio.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_MICROPHONE.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Microphone.html#setRate%28%29)
