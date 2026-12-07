# Microphone.rate

[English](../en/Microphone.rate.md)

Читает выбранное обозначение частоты в килогерцах. Коды 5, 11, 22 и 44 обозначают 5,512, 11,025, 22,05 и 44,1 кГц.

## Синтаксис

```actionscript
rate:Number
```

## Доступность

- Классический Flash Player 6–8 в диапазоне справочника AVM1.
- FlashVM предоставляет в SWF 6–8 один явно разрешённый источник записи. Для публикации RTMP с рабочего стола нужны провайдер сеансов и разрешение устройства.

## Пример

Разрешите источник в приложении-хосте. Перечисление устройств и чтение свойств доступны без публикации потока.

```actionscript
var mic = Microphone.get();
if (mic) { trace(mic.rate); }
```

## См. также

[Microphone](Microphone.md) · [Microphone.setRate](Microphone.setRate.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_MICROPHONE.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Microphone.html#rate)
