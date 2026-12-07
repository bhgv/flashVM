# Microphone.get

[English](../en/Microphone.get.md)

Возвращает разрешённый объект записи. Без разрешения или при недоступном индексе возвращает null.

## Синтаксис

```actionscript
get([index:Number]):Microphone
```

## Параметры

- `index` — Необязательный индекс устройства. FlashVM предоставляет один разрешённый слот с индексом 0. При пропуске выбирается этот слот.

## Доступность

- Классический Flash Player 6–8 в диапазоне справочника AVM1.
- FlashVM предоставляет в SWF 6–8 один явно разрешённый источник записи. Для публикации RTMP с рабочего стола нужны провайдер сеансов и разрешение устройства.

## Пример

Разрешите источник в приложении-хосте. Перечисление устройств и чтение свойств доступны без публикации потока.

```actionscript
var mic = Microphone.get(0);
if (mic) { trace(mic.name); }
```

## См. также

[Microphone](Microphone.md) · [Microphone.names](Microphone.names.md) · [Microphone.index](Microphone.index.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_MICROPHONE.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Microphone.html#get%28%29)
