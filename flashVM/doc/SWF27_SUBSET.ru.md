# SWF27 и Flash Player 16 (R28)

[English](SWF27_SUBSET.md) · [Роадмап](SWF13_3D_ROADMAP.ru.md) ·
[SWF26](SWF26_SUBSET.ru.md) · [Профили API](AVM2_API_PROFILE.ru.md)

<a id="targets"></a>
## v0.2835 — Инструменты SWF27 и предел FP16

AUTO выбирает FP16 (1600) для SWF27. Явный [`FVM_AVM2_API_FP16`](../include/flashvm/avm2_api_profile.h#L36) ограничивает
каждый вызывающий план версией его контейнера. Для SWF26 сохраняется предел FP15
даже при загрузке из SWF27. [Общая таблица](../../common/as3profile/swf_levels.inc).
ABC 46.16, теги, допуск AVM1 и бюджеты памяти прежние. SWF28+, неизвестные профили
и неподдерживаемые замены отклоняются до публикации. Каталог FP16 пока неполон.

[SWL](../../linker/swl_link_abc_movie_ex.ru.md) и [компилятор C99](../../disVM/compiler/dvm_compile_as3_project_ex.ru.md)
создают SWF9–27 FWS/CWS и SWF13–27 ZWS при включённом кодировщике.
Пример — `swl abc out.swf init.abc --swf-version 27 --zws`.
[Матрица планов](../tests/avm2_container_versions.cpp) проверяет 21 профиль ×
19 × 19 пар версий × два движка. [Тест линкера](../tests/avm2_container_linker.py)
проигрывает 53 файла с ZWS и 38 без него. [Тест компилятора](../../disVM/compiler/tests_as3_target_playback.py)
проверяет 15 версий × два режима сцены × два режима оптимизации × три формата,
независимую распаковку и некорректные замены.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_AVM2_API_FP16` | enum constant | [include/flashvm/avm2_api_profile.h:36](../include/flashvm/avm2_api_profile.h#L36) |
<!-- source-links:end -->
