# Контейнеры SWF21–24 и точные цели toolchain (R24)

[English](SWF24_SUBSET.md) · [Роадмап](SWF13_3D_ROADMAP.ru.md) ·
[Предыдущее подмножество](SWF20_SUBSET.ru.md) · [Профили API](AVM2_API_PROFILE.ru.md)

Версия 0.2772 расширяет допускаемое **подмножество контейнеров**, а не
полный каталог Flash Player 11.8–13. Каждый фильм сохраняет свой потолок
и запрошенный профиль. Версии Player приведены в исторической
[таблице SWF](https://github.com/ruffle-rs/ruffle/wiki/SWF-version-chart).

| SWF | AUTO / максимум | Форматы |
| --- | --- | --- |
| 21 | FP11.8 (1108) | FWS, CWS, ZWS |
| 22 | FP11.9 (1109) | FWS, CWS, ZWS |
| 23 | FP12 (1200) | FWS, CWS, ZWS |
| 24 | FP13 (1300) | FWS, CWS, ZWS |

AUTO и явный выбор используют общую таблицу версий. Неверный ID
профиля (в том числе значения между 11.9 и 12) отклоняется без
изменения выбора. Явный более строгий профиль действует и для
нового фильма. Встроенный, загруженный или worker-фильм старой
версии не повышается новым корнем. ABI, верификатор ABC 46.16,
набор тегов и бюджеты прежние. Другой байткод, неизвестные теги,
SWF25+ и AVM1 в новых контейнерах всё ещё отклоняются с сохранением
прежнего корня.

SWL 0.3.38 и C99-компилятор создают точные SWF9–24 FWS/CWS и SWF13–24
ZWS (при включённом encoder). Прежние цели SWF9 по умолчанию и SWF10
для winding сохранены. Нативный вход компилятора и проверка целей
Limbo IDE worker расширены до того же диапазона без изменения
ячеек протокола. Это не реализация baselineExtended, RectangleTexture,
ATF v2, GameInput или остальных новых API R24: каждому нужны собственные
семантические и версионные тесты.

## Проверено в Linux x86-64

- Строгая автономная сборка VM C90/C++98, 1074 единицы. 9216 комбинаций
  независимых планов: 16 корневых × 16 отдельных × 18 профилей × 2
  движка; реальные входы JIT без fallback, GC и откат.
- Проверка прежних имён: 35490 точных допусков и 180 допусков синхронизации.
- Линкер C99: проверки, исходные ABC/SWLP1/SWC с точной целью,
  независимые zlib/lzma, FWS/CWS с отключённым encoder; 44 файла
  линкера с ZWS и 32 без, оба движка.
- Сервис C99 Coco/R проверен с LZMA и без неё. Независимое воспроизведение
  144 скомпилированных SWF13–24 (12 версий × 2 режима сцены × 2 режима
  оптимизации × 3 формата), 288 исполнений. Неверные, слишком большие и
  будущие заголовки отвергаются без замены прежнего фильма.

Это ручные сборки GCC/G++ в хостовом окружении с имеющимся компилятором
Coco/R из исходников, не проверка CMake, физических устройств или других ОС.
Полное исполнение Dis worker/графический выбор цели, сравнение с
независимым историческим эталоном и R24/R25 остаются открыты.

```sh
python3 flashVM/tests/avm2_container_linker.py PATH_TO_FLASHVM_TEST PATH_TO_SWL
python3 disVM/compiler/tests_as3_target_playback.py --compiler PATH_TO_C_TEST --runner PATH_TO_AVM2_ZWS_TEST
```

[Общая таблица версий](../../common/as3profile/swf_levels.inc) ·
[Пределы](../src/swf/format_constants.h) · [Матрица](../tests/avm2_container_versions.cpp) ·
[API линкера](../../linker/swl_link_abc_movie_ex.ru.md) ·
[API компилятора](../../disVM/compiler/dvm_compile_as3_project_ex.ru.md).

**0.2773:** [ATF v2 для SWF21+](AVM2_STAGE3D_ATF_V2.ru.md) подключён к существующему API 2D; остальные API R24 остаются открыты.

**0.2774:** [stopAllMovieClips](AVM2_STOP_ALL_MOVIE_CLIPS.ru.md) подключён; проверены доступное поддерево, sandbox, общий бюджет.

**0.2775:** [Согласование профилей Stage3D](AVM2_STAGE3D_PROFILE_MATCHING.ru.md) — допуск BASELINE_EXTENDED (FP11.8), фактический Context3D.profile и аппаратное согласование (FP12) с асинхронным отказом CPU-провайдера; реальный extended/GPU остаются открыты.

**0.2776:** [Подсказка bufferUsage](AVM2_CONTEXT3D_BUFFER_USAGE.ru.md) — FP12/SWF23, константы STATIC_DRAW/DYNAMIC_DRAW, необязательные аргументы обеих фабрик, нативная метаинформация, аппаратная оптимизация открыта.

**0.2777:** [RectangleTexture BGRA/NPOT](AVM2_RECTANGLE_TEXTURE.ru.md) — FP11.8/SWF21, один уровень до 2048, загрузка, RTT, clamp/no-mip; extended/packed форматы открыты.

**0.2778:** [CPU baselineExtended](AVM2_STAGE3D_EXTENDED.ru.md) — явное включение, RGBA8 2D/NPOT до 4096, 13 mip; cube/ATF и GPU не расширены.

**0.2779:** [AGAL wrap U/V](AVM2_STAGE3D_WRAP.ru.md) — SWF24/FP13, независимые оси, 2D; динамический setSamplerStateAt и GPU остаются открыты.

**0.2780:** [Нативное состояние fs](GRAPHICS_PROGRAM_SAMPLER_STATE.ru.md) — bank, ignoresampler, общий preflight и расчёт работы; AS3 допуск ещё открыт.

**0.2781:** [Гостевое состояние fs](AVM2_CONTEXT3D_SET_SAMPLER_STATE.ru.md) — FP11.6/SWF19, три класса, метод и AGAL ignoresampler; оси FP13/SWF24, CPU-подмножество, GPU остаётся открытым.

**0.2782:** [Нативный GameInput](GAME_INPUT_HOST.ru.md) — контекстный реестр, копии, поколения, атомарные снимки; AVM2 и OS-адаптеры открыты.

**0.2783:** [Опрос GameInput AVM2](AVM2_GAME_INPUT.ru.md) — FP11.8/SWF21, три класса, идентичность, enabled и выборки; события, кэш и OS-порты открыты.

**0.2784:** [Типизированный GameInputEvent](AVM2_GAME_INPUT.ru.md) — четвёртый класс FP11.8/SWF21, device, три константы, clone, ручная доставка AS3 и GC; автоматическая доставка хоста, CHANGE, кэш и OS-порты открыты.

**0.2785:** [Автоматические события GameInput](AVM2_GAME_INPUT.ru.md) — deviceAdded/deviceRemoved при опросе владельца, слабые источники, стабильная идентичность и схлопывание снимков; DEVICE_UNUSABLE, CHANGE, sampleInterval, кэш и OS-порты открыты.

**0.2786:** [CHANGE контролов GameInput](AVM2_GAME_INPUT.ru.md) — одно событие на изменённый включённый контрол за тик, включая возврат к прежнему значению; новые выборки отложены, выключение сбрасывает отметки; DEVICE_UNUSABLE, sampleInterval, кэш и OS-порты открыты.

**0.2787:** [События доступности GameInput](AVM2_GAME_INPUT.ru.md) — явная нативная доступность без отключения, типизированный DEVICE_UNUSABLE, стабильная идентичность и восстановление enabled; sampleInterval, кэш, полный исторический порядок событий и OS-порты открыты.
