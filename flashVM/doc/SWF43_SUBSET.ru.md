# SWF43 и Flash Player 32 (R44)

[Запускатель AS3](../../tools/native-as3/run_trace.py) сверяет версию после записи размеров сцены и частоты кадров. Соберите `flashvm_tests_avm2_timeline` с включёнными тестами на машине сборки и выполните `ctest -R flashvm_tests_as3_threshold_swf` в каталоге сборки. Каждый из 35 тестов компилирует [ThresholdMovie](../examples/actionscript/bitmap_threshold/ThresholdMovie.as) с оптимизацией FIR и без неё. Эталонная трасса проверяет перекрытие, маску и число совпадений. Этот набор покрывает одну общую операцию во всех версиях Player. Для AIR действуют отдельные правила допуска.

[English](SWF43_SUBSET.md) · [Роадмап](SWF13_3D_ROADMAP.ru.md) ·
[SWF42](SWF42_SUBSET.ru.md) · [Профили API](AVM2_API_PROFILE.ru.md)

<a id="targets"></a>
## v0.2853 — SWF39–43 в инструментах AS3 и VM

SWF43 задаёт предел международной линейки Player. Передайте SWL `--swf-version 43` или выберите точную версию через мост компилятора Dis. До загрузки примените `fvm_context_set_avm2_api_profile(context, FVM_AVM2_API_FP32)`. AUTO использует уровень объявляющего контейнера. Меньший предел хоста действует отдельно для каждого фильма. Автообновления и календарной блокировки нет.

### Проверка R40–R48

- R40–R44 включают [SWF39](SWF39_SUBSET.ru.md), [SWF40](SWF40_SUBSET.ru.md), [SWF41](SWF41_SUBSET.ru.md), [SWF42](SWF42_SUBSET.ru.md) и SWF43. [Сверка FP20–30](PLAYERGLOBAL_FP20_30.csv) заканчивается на FP30. Для FP31 и FP32 ещё нужны независимые сборки SDK и каталоги членов.
- R45 охватывает SWL 0.3.56 с ZWS и без него, 101 и 70 фильмов линкера и 124 комплекта по три кодировки, собранных через Coco/R, FIR и AS3. Каждый проверен в обоих режимах. Селектор IDE Dis обновлён в исходниках. Ещё нужен запуск интерфейса на целевой платформе.
- R46 охватывает 90 650 сочетаний корня, дочернего фильма, профиля и движка, а также 5256 отказов с сохранением исходного корня. См. `avm2_container_versions.cpp`, `swf_player_boundaries.cpp` и `avm2_file_chooser.cpp` в tests. Под ASan/UBSan отдельно проверены парсер, файловый хост и выбор аудиовыхода. Остаются длительный фаззинг и проверка утечек.
- R47 охватывает Linux x86-64, интерпретатор и нативный JIT, 128 восстановлений эталонного устройства, AGAL2 MRT и текстуры половинной точности на программной Mesa, PCM для SWF9–43, проверки потоков, камеры, микрофона и видеослужб. Остаются физические драйверы, остальные ABI процессоров, ОС, адаптеры и замеры производительности.
- Для приёмки R48 нужны оставшиеся проверки совместимости, документации, независимых примеров и платформ. Допуск заголовка не гарантирует поддержку всех API и инструкций. AIR рассматривается отдельно.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_AVM2_API_FP32` | enum constant | [include/flashvm/avm2_api_profile.h:52](../include/flashvm/avm2_api_profile.h#L52) |
| `fvm_context_set_avm2_api_profile` | function | [include/flashvm/avm2_api_profile.h:81](../include/flashvm/avm2_api_profile.h#L81) |
<!-- source-links:end -->
