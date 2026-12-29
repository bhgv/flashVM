# SWF26 и Flash Player 15 (R27)

[English](SWF26_SUBSET.md) · [Роадмап](SWF13_3D_ROADMAP.ru.md) ·
[SWF25](SWF25_SUBSET.ru.md) · [Профили API](AVM2_API_PROFILE.ru.md)

Изменения FP15 перечислены в [описании выпуска Adobe](https://community.adobe.com/questions-638/12-9-2014-release-flash-player-15-703501).
Здесь описана проверенная часть FlashVM. Мобильные расширения AIR и проверка
на физических устройствах учитываются отдельно.

<a id="targets"></a>
## v0.2832 — Цели SWF26 и профили вызывающего кода FP15

В SWF26 режим AUTO выбирает FP15 (1500). До загрузки можно явно задать
[`FVM_AVM2_API_FP15`](../include/flashvm/avm2_api_profile.h#L35). Коду SWF25 доступен максимум FP14 даже при корне SWF26.
Неизвестный профиль, SWF27+, новые ревизии ABC и AVM1 внутри SWF26 отклоняются.
Проверка ABC 46.16, набор тегов и бюджеты прежние. Исторический каталог API неполон.

Пределы задаёт [общая таблица](../../common/as3profile/swf_levels.inc).
Для [SWL](../../linker/swl_link_abc_movie_ex.ru.md) и
[сервиса C99](../../disVM/compiler/dvm_compile_as3_project_ex.ru.md) версия точная.
Пример команды — `swl abc out.swf init.abc --swf-version 26 --zws`. Без кодировщика
уберите `--zws` для CWS или выберите `--uncompressed` для FWS. Автопонижения нет.

[Матрица](../tests/avm2_container_versions.cpp) проверяет 20 профилей × 18 × 18
пар версий × два движка. [Тест линкера](../tests/avm2_container_linker.py)
проигрывает 50 файлов с ZWS и 36 без него. [Тест компилятора](../../disVM/compiler/tests_as3_target_playback.py)
проверяет 14 версий × два режима сцены × два режима оптимизации × три формата,
независимую распаковку и отказ от некорректной замены.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_AVM2_API_FP15` | enum constant | [include/flashvm/avm2_api_profile.h:35](../include/flashvm/avm2_api_profile.h#L35) |
<!-- source-links:end -->
