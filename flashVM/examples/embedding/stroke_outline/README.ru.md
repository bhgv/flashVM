# C89: разворот и проекция обводки

[English](README.md) · [main.c](main.c) · [C API](../../../doc/FVM_PATH_STROKE_OUTLINE.ru.md)

Из каталога компонента flashVM:

```sh
cmake -S . -B build-stroke -DFVM_DEFS_FILE="$PWD/cmake/profiles/minimal.defs" -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_EXAMPLES=ON
cmake --build build-stroke --target flashvm_examples_embedding_stroke_outline_main
ctest --test-dir build-stroke -R '^flashvm_examples_embedding_stroke_outline_main$' -V
```

1. Построить осевую линию от (0,0) до (100,0).
2. Развернуть в 12 локальных пикселей, плоский старт и квадратный конец. Контур обводки — собственный путь с одинаковым обходом полигонов.
3. Задать глубину z=x, фокус 100 и перенос (40,30) в пикселях устройства. Спроецировать и отсечь контур в 128×80.
4. Проверить точку (70,30) без обводки, по правилу nonzero. Результат: `projected stroke interior: 1`.
5. Освободить все четыре пути, в том числе при ошибке. SDK растеризации не нужен.

- [fvm_path_stroke_outline](../../../doc/FVM_PATH_STROKE_OUTLINE.ru.md): покрытие, селекторы, границы, владение.
- [fvm_scene3d_project_fill_path_device](../../../doc/FVM_SCENE3D_PROJECT_FILL_PATH_DEVICE.ru.md): проекция и отсечение.
- [fvm_path_hit_test](../../../include/flashvm/path.h#L103): попадание в точку (толщина 0 для заливки).

Построить экранное покрытие через [fvm_scene3d_screen_stroke_outline_device](../../../doc/FVM_SCENE3D_SCREEN_STROKE_OUTLINE_DEVICE.ru.md), общий API для рендера и hit test. В (80,35) локальная полуширина в проекции 3.6, экранная — шесть пикселей. Ожидается `normal/screen edge: 0/1`. Дополнительный путь освобождается при любом исходе.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_path_hit_test` | function | [include/flashvm/path.h:103](../../../include/flashvm/path.h#L103) |
| `fvm_path_stroke_outline` | function | [include/flashvm/stroke_outline.h:48](../../../include/flashvm/stroke_outline.h#L48) |
| `fvm_scene3d_project_fill_path_device` | function | [include/flashvm/scene3d.h:580](../../../include/flashvm/scene3d.h#L580) |
| `fvm_scene3d_screen_stroke_outline_device` | function | [include/flashvm/scene3d.h:620](../../../include/flashvm/scene3d.h#L620) |
<!-- source-links:end -->
