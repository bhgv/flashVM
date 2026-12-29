# Контейнер SWF25 и точные цели (R26)

[English](SWF25_SUBSET.md) · [Роадмап](SWF13_3D_ROADMAP.ru.md) ·
[SWF21–24](SWF24_SUBSET.ru.md) · [Профили API](AVM2_API_PROFILE.ru.md)

Версия 0.2795 допускает SWF25 FWS/CWS/ZWS с AUTO/максимумом FP14 (1400).
См. [исторический релиз Flash Player](https://community.adobe.com/questions-638/6-10-14-release-flash-player-14-700979)
и [таблицу версий SWF](https://github.com/ruffle-rs/ruffle/wiki/SWF-version-chart).
Это расширение контейнера и цели, а не полный каталог FP14.

[Общая таблица](../../common/as3profile/swf_levels.inc) используется C API,
фильтром имён и C99-компилятором. Явный FP14 ограничивается версией
контейнера каждого плана. Импорт, рабочие потоки и неудачные замены не
повышают потолок до уровня корневого фильма. ABI, верификатор ABC 46.16,
теги, политика AVM1 и бюджеты прежние. SWF26+, неизвестные теги/ABC и
номера профилей отвергаются без замены канонического фильма.

[Линкер](../../linker/swl_link_abc_movie_ex.ru.md) и
[C99-компилятор](../../disVM/compiler/dvm_compile_as3_project_ex.ru.md)
выдают точные SWF9–25 FWS/CWS и SWF13–25 ZWS (при наличии кодировщика).
Декодер запроса Exact в Limbo IDE ограничивался SWF17, хотя кодировщик
принимал более новые версии; границы выводятся из одного диапазона
9–25 включительно, формат ячеек не изменён.
См. [пример IDE](../../ide/dis/examples/as3-target/README.ru.md).

## Проверки

- Нативный C90/C++98: [независимая матрица](../tests/avm2_container_versions.cpp),
  10 982 проверки в интерпретаторе и нативном JIT; исторические имена API,
  синхронизация, Stage3D, GameInput.
- Строгий C99 линкер и компилятор с LZMA SDK и без него, точный
  выход SWL (47/34 фильма), независимая проверка ZWS; 156 фильмов
  SWF13–25 из Coco/R в трёх форматах, 312 исполнений.
- Исходники и пример Limbo обновлены, реальный запуск Dis worker
  остаётся отложенной задачей.

AGAL2, согласование Standard, float-текстуры, несколько целей рендера,
сравнение с историческими плеерами/устройствами и приёмка R25 остаются
открытыми. Поддержка Standard пока не объявляется.

## 0.2828 · Stage3D

[Standard / AGAL2](GRAPHICS_AGAL2.ru.md#guest-standard-02828) · [fvm_stage3d_configure_standard_reference](FVM_STAGE3D_CONFIGURE_STANDARD_REFERENCE.ru.md)

0.2831 · [Context3D.setRenderToTexture · MRT](AVM2_CONTEXT3D_SET_RENDER_TO_TEXTURE.ru.md#mrt)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_stage3d_configure_standard_reference` | function | [include/flashvm/stage3d.h:90](../include/flashvm/stage3d.h#L90) |
<!-- source-links:end -->
