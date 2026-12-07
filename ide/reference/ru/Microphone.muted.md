# Microphone.muted

[English](../en/Microphone.muted.md)

Проверяет недоступность записи. При смене состояния onStatus может получить Microphone.Unmuted и Microphone.Muted.

## Синтаксис

```actionscript
muted:Boolean
```

## Доступность

- Классический Flash Player 6–8 в диапазоне справочника AVM1.
- FlashVM предоставляет в SWF 6–8 один явно разрешённый источник записи. Для публикации RTMP с рабочего стола нужны провайдер сеансов и разрешение устройства.

## Пример

Разрешите источник в приложении-хосте. Перечисление устройств и чтение свойств доступны без публикации потока.

```actionscript
var mic = Microphone.get();
if (mic) { trace(mic.muted); }
```

## См. также

[Microphone](Microphone.md) · [Microphone.activityLevel](Microphone.activityLevel.md) · [NetStream.attachAudio](NetStream.attachAudio.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_MICROPHONE.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Microphone.html#muted)
