# Состояние семплеров Stage3D

**0.2806:** [Полный нативный банк AGAL2](GRAPHICS_AGAL2.ru.md#samplers-02806) содержит 16 слотов с дополнительными функциями. Старый API имеет восемь слотов; при потере все состояния сбрасываются.

Нативный этап v0.2780 вводит банк из восьми слотов fs в GraphicsDevice.
Никаких новых полей в публичных структурах. Начальные значения: repeat
на обеих осях, nearest, без mip. Обычная привязка шейдера копирует его
параметры для используемых fs; не затрагивает остальные слоты. Флаг AGAL
ignoresampler (бит 2 особого ниббла) при явном
[`FVM_GRAPHICS_PROGRAM_FP11_6_IGNORE`](../include/flashvm/graphics_program.h#L80) сохраняет банк; остальные особые
биты по-прежнему отклоняются. Неудачный upload/bind не меняет банк.
Успешная замена уже привязанной программы также применяет её значения,
кроме ignoresampler (явный контракт эталонной реализации).

[`fvm_graphics_program_sampler`](../include/flashvm/graphics_program.h#L212) читает **заявленное** состояние программы,
[`fvm_graphics_program_get_sampler_state`](../include/flashvm/graphics_program.h#L110) — **действующее** в контексте.
Вызов непривязанной программы сохраняет старое поведение (заявленное
состояние, для ignoresampler — банк). Привязка null снимает программу,
но не сбрасывает банк. Потеря устройства делает API недоступным.

CPU preflight, непосредственный tex, выбор mip/LOD и расчёт числа
чтений/работы соседних фрагментов используют один снимок параметров.
Cube допускает только clamp/clamp; RectangleTexture — clamp/clamp без mip;
несовместимые состояния отклоняются до вывода. GPU не заявлен.

[Установка](FVM_GRAPHICS_PROGRAM_SET_SAMPLER_STATE.ru.md) ·
[Чтение](FVM_GRAPHICS_PROGRAM_GET_SAMPLER_STATE.ru.md) ·
[Upload flags](FVM_GRAPHICS_PROGRAM_UPLOAD_OPTIONS.ru.md).
[Нативный тест](../tests/graphics_program_sampler_state.c): смена
программ, независимые слоты, ручная установка, игнорирование, перезагрузка,
реальные цвета, растровые соседи, бюджет, NPOT, потеря и отказы.
AS3 setSamplerStateAt и константы FP11.6 — следующий этап.

[Historical contract / Исторический контракт](https://airsdk.dev/reference/actionscript/3.0/flash/display3D/Context3D.html#setSamplerStateAt()).

**0.2781:** [Гостевое состояние fs](AVM2_CONTEXT3D_SET_SAMPLER_STATE.ru.md) — FP11.6/SWF19, три класса, метод и AGAL ignoresampler; оси FP13/SWF24, CPU-подмножество, GPU остаётся открытым.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_GRAPHICS_PROGRAM_FP11_6_IGNORE` | macro / define | [include/flashvm/graphics_program.h:80](../include/flashvm/graphics_program.h#L80) |
| `fvm_graphics_program_get_sampler_state` | function | [include/flashvm/graphics_program.h:110](../include/flashvm/graphics_program.h#L110) |
| `fvm_graphics_program_sampler` | function | [include/flashvm/graphics_program.h:212](../include/flashvm/graphics_program.h#L212) |
<!-- source-links:end -->
