# SWF28 и Flash Player 17 (R29)

[English](SWF28_SUBSET.md) · [Роадмап](SWF13_3D_ROADMAP.ru.md) ·
[SWF27](SWF27_SUBSET.ru.md) · [Профили API](AVM2_API_PROFILE.ru.md)

<a id="targets"></a>
## v0.2838 — SWF28, FP17 и сравнение исторических SDK

AUTO выбирает FP17 (1700) для SWF28. Явный [`FVM_AVM2_API_FP17`](../include/flashvm/avm2_api_profile.h#L37) ограничен
[версией вызывающего фильма](../../common/as3profile/swf_levels.inc).
ABC 46.16, теги, правила AVM1 и бюджеты прежние. SWF29+ и неизвестные
профили отклоняются без замены активного плана.
[SWL](../../linker/swl_link_abc_movie_ex.ru.md) и [C99](../../disVM/compiler/dvm_compile_as3_project_ex.ru.md)
выдают SWF9–28 FWS/CWS и SWF13–28 ZWS с кодировщиком. [Матрица](../tests/avm2_container_versions.cpp)
охватывает 22 профиля × 20 × 20 пар SWF × два движка. [Тест линкера](../tests/avm2_container_linker.py)
проигрывает 56 файлов с ZWS и 40 без него. [Тест компилятора](../../disVM/compiler/tests_as3_target_playback.py)
проверяет 192 фильма в обоих движках с независимой распаковкой.

## Проверка SDK и открытые задачи

[playerglobal.swc](https://github.com/nexussays/playerglobal) ·
[CSV](PLAYERGLOBAL_FP13_20.csv) · [Python](../scripts/check_playerglobal_delta.py) ·
[ABC](../tests/reference/player9_members.cpp)

Нужны доверенные локальные SDK от `13.0/playerglobal.swc` до `20.0/playerglobal.swc`.
Архивы SDK хранятся отдельно. Внутренние библиотеки имеют версию SWF10
независимо от цели. Декодер читает объявления ABC без исполнения кода.
Исключён создаваемый компилятором RSL Sprite с меняющимся хешем.
CSV фиксирует SHA-256, числа определений и членов классов и экземпляров,
добавления, удаления и доступные скаляры. Для сравнения версий используйте
`--write FILE`. Сигнатуры, наследование, доступность и поведение требуют отдельных проверок.

```sh
cmake -S flashVM -B build -DFVM_BUILD_TESTS=ON -DFVM_PLAYERGLOBAL_ROOT=/path/to/playerglobal
cmake --build build --target flashvm_player9_members
ctest --test-dir build -R '^flashvm_playerglobal_delta$' --output-on-failure
```

FP17 добавил шесть объявленных членов относительно FP16. Вызывающий код FP17
читает `Context3DProfile.STANDARD_EXTENDED` как `standardExtended`.
[Справка AIR](https://airsdk.dev/reference/actionscript/3.0/flash/display3D/Context3DProfile.html)
связывает профиль с AGAL3 и инстансингом. В FlashVM нет такого устройства.
Прямые запросы и поиск аппаратного профиля дают асинхронную ошибку, сохраняя
старое устройство и имя профиля. Более старый код получает синхронный отказ.
Это политика провайдера FlashVM. Поведение исторических драйверов и пять
добавлений AVSegmentedSource/AVTimeline остаются непроверенными.
[Гостевые пробы](../tests/avm2_stage3d_matching_fp16.inc) охватывают три варианта запроса.

В очереди остаются анизотропная фильтрация FP14, видеотекстуры, события масштаба
и управление backbuffer FP15, отступы субтитров FP16 и медиавызовы AV.
Данные последующих SDK служат для сравнения. Объявление у Array само по себе
не определяет поведение типизированного Vector.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_AVM2_API_FP17` | enum constant | [include/flashvm/avm2_api_profile.h:37](../include/flashvm/avm2_api_profile.h#L37) |
<!-- source-links:end -->
