# Context3D.setSamplerStateAt (FP11.6 / SWF19)

FlashVM v0.2781 открывает AVM2 доступ к существующему [эффективному банку семплеров](GRAPHICS_PROGRAM_SAMPLER_STATE.ru.md).
Три класса и метод допускаются от SWF19/FP11.6 по **вызывающему** плану ABC
и выбранному потолку API. Заимствованные Context3D, класс и функция не
обходят допуск. Компилятор использует общую таблицу порогов имён классов.

`setSamplerStateAt(sampler:int, wrap:String, filter:String, mipfilter:String):void`
принимает ровно четыре аргумента, слоты 0–7. Три неизменяемых класса
констант из `flash.display3D`:

| Класс | Константа | Точное значение | Минимум |
| --- | --- | --- | --- |
| Context3DWrapMode | CLAMP / REPEAT | clamp / repeat | FP11.6 |
| Context3DWrapMode | CLAMP_U_REPEAT_V / REPEAT_U_CLAMP_V | clamp_u_repeat_v / repeat_u_clamp_v | FP13 / SWF24 |
| Context3DTextureFilter | NEAREST / LINEAR | nearest / linear | FP11.6 |
| Context3DMipFilter | MIPNONE / MIPNEAREST / MIPLINEAR | mipnone / mipnearest / miplinear | FP11.6 |

Аргументы преобразуются по порядку до получения живого устройства.
Неверный слот, неизвестные строки и преждевременные раздельные оси дают
ArgumentError #2004; неверное число аргументов — #1063. Удалённый receiver
отклоняется существующим механизмом ошибок Context3D. Ошибочные операции
не меняют банк. После потери контекста новый начинает с repeat, nearest,
без mip.

Program3D.upload допускает флаг AGAL1 ignoresampler только от FP11.6.
Привязка обычной программы и повторная загрузка привязанной пары применяют
объявленное состояние используемых слотов; ignoresampler сохраняет
эффективное. Несовместимое состояние cube/rectangle отклоняется до
выборки и рисования. Действуют те же ограничения осей, что и для
[AGAL wrap](AVM2_STAGE3D_WRAP.ru.md).

Это эталонное CPU-подмножество, не физический GPU и не полное историческое
совпадение исключений/драйверов. Фильтры FP14+ и расширенные форматы
текстур остаются открытыми.

Проверки: [ABC](../tests/avm2_stage3d_sampler_state.cpp) — 80 сочетаний
SWF18/19/23/24, AUTO и четырёх явных потолков, порядка смешанных доменов,
интерпретатора и нативного JIT; рефлексия, заимствование, загрузка, банк,
ошибки и потеря контекста. [C90](../tests/graphics_program_sampler_state.c)
проверяет цвета, LOD, бюджет и предварительные проверки;
[каталог](../tests/avm2_api_profiles.cpp) — 540 допусков Stage3D;
[компилятор](../../disVM/compiler/test_as3_target.c) — запрещённые импорты
и точные цели с ZWS и без него.

Историческая документация: [метод](https://airsdk.dev/reference/actionscript/3.0/flash/display3D/Context3D.html#setSamplerStateAt()) ·
[wrap](https://airsdk.dev/reference/actionscript/3.0/flash/display3D/Context3DWrapMode.html) ·
[filter](https://airsdk.dev/reference/actionscript/3.0/flash/display3D/Context3DTextureFilter.html) ·
[mip](https://airsdk.dev/reference/actionscript/3.0/flash/display3D/Context3DMipFilter.html).
