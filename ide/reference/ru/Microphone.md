# Microphone

[English](../en/Microphone.md)

Выбирает разрешённый источник звука. Позволяет наблюдать за его активностью или подключить к NetStream для публикации моно PCM.

## Синтаксис

```actionscript
Microphone
```

## Доступность

- Классический Flash Player 6–8 в диапазоне справочника AVM1.
- FlashVM предоставляет в SWF 6–8 один явно разрешённый источник записи. Для публикации RTMP с рабочего стола нужны провайдер сеансов и разрешение устройства.

## Пример

Разрешите источник в приложении-хосте. Перечисление устройств и чтение свойств доступны без публикации потока.

```actionscript
var mic = Microphone.get();
if (mic) { mic.setRate(22); mic.setGain(50); trace(mic.name); }
```

## См. также

[Microphone.get](Microphone.get.md) · [Microphone.setRate](Microphone.setRate.md) · [Microphone.setGain](Microphone.setGain.md) · [NetStream.attachAudio](NetStream.attachAudio.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_MICROPHONE.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Microphone.html)
