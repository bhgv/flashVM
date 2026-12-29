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

<a id="preserve"></a>
## v0.2833 — Очистка целей FP15 и перенос D24S8

FP15 должен действовать и при выборе текстуры, и при рисовании или
`drawToBitmapData`. Старому коду нужна очистка с ненулевой эффективной маской.
Добавление MRT-выхода старым кодом возвращает это требование для области.
Запрет обратной связи, ограничения форматов и учёт работы сохранены.
Публичные функции C по-прежнему выделяют свежую глубину.

Например, после `setRenderToTexture(a, true)` вызовите
`clear(1, 0, 0, 1, 0, 173, 7)` и `setRenderToTexture(b, true)`.
Для двух выборов FP15 с одинаковыми размерами и числом проб устройство CPU
передаёт ту же память D24S8. Цвет у b остаётся собственным. Маска 1 очищает
только цвет, 2 — глубину, 4 — трафарет. При неизвестном содержимом плоскости
очистите её явно. Отключение глубины, смена размеров или проб, возврат к back,
перенастройка, удаление или потеря контекста прерывают перенос. Новая D24S8
начинается с глубины 1 и нулевого трафарета. Кэш после разрыва отсутствует.

[Гостевой тест](../tests/avm2_stage3d_preserve.inc) проверяет общий контекст
SWF25 и SWF26, все пробы D24S8, RGBA8 и RGBA16F, неверную грань, нехватку
памяти, маски, чтение, рисование и потерю контекста.
[Выбор](../src/avm2/stage3d_render_target.cpp) · [Реализация CPU](../src/capi/graphics_target.c).
Аппаратные драйверы и правила AIR/mobile проверяются отдельно.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_AVM2_API_FP15` | enum constant | [include/flashvm/avm2_api_profile.h:35](../include/flashvm/avm2_api_profile.h#L35) |
<!-- source-links:end -->
