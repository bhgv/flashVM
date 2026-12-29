# SWF35 и Flash Player 24 (R36)

[English](SWF35_SUBSET.md) · [Роадмап](SWF13_3D_ROADMAP.ru.md) ·
[SWF34](SWF34_SUBSET.ru.md) · [Профили API](AVM2_API_PROFILE.ru.md)

<a id="targets"></a>
## v0.2848 — SWF35 и метаданные сферического видео

AUTO выбирает FP24 (2400) для SWF35. Цель доступна в плеере, компиляторе
C99 Coco/R, SWL 0.3.48 и селекторе Dis IDE. Проверки охватывают 42 282
сочетания профилей и контейнеров, 276 фильмов из исходников на обоих
движках и 77/54 файла линкера с ZWS и без него.

[Заголовки MP4 от хоста](FVM_AVM2_NET_STREAM_SET_MP4_METADATA.ru.md) ·
[Сравнение SDK](PLAYERGLOBAL_FP20_30.csv) · [Гостевой тест](../tests/avm2_stream_mp4.cpp)

В [описании FP24](https://community.adobe.com/questions-638/12-13-2016-release-flash-player-24-712842)
поле `sphericalVideoInfo` принадлежит аргументу `client.onMetaData`.
В SDK у NetStream нет отдельного геттера для этого поля. Поддержан
[Spatial Media v1](https://github.com/google/spatial-media/blob/master/docs/spherical-video-rfc.md).
XML передаётся как текст. Проекция, декодирование пакетов MP4, формат v2
и аппаратная проверка видеотекстур остаются отдельными задачами.
12 гостевых проверок используют SWF34/35 с AUTO, FP23 и FP24 на обоих
движках, сборку строк перед пополнением буфера и контроль входов в JIT.

Сравнение SDK также показало изменения TransformGestureEvent и Keyboard.
Остаются проверка поведения устройств и разделение разрешений на захват по протоколам.
