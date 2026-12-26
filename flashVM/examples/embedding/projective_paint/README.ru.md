# C89: подготовка и выборка обратной проекции

[English](README.md) · [main.c](main.c) · [C API](../../../doc/FVM_PROJECTIVE_PAINT.ru.md)

Из каталога компонента flashVM:

```sh
cmake -S . -B build-paint -DFVM_DEFS_FILE="$PWD/cmake/profiles/minimal.defs" -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_EXAMPLES=ON
cmake --build build-paint --target flashvm_examples_embedding_projective_paint_main
ctest --test-dir build-paint -R '^flashvm_examples_embedding_projective_paint_main$' -V
```

1. Мировая z=x, фокус=100. Локальная (25,25) переходит в (20,20) сцены.
2. Affine хоста умножает на (1,5;1,25) и добавляет (8,7); результат (38,32).
3. Подготовить копию карты и обратить точку. Выборка при x=200 за горизонтом (нет видимой локальной точки исходной плоскости).
4. Не нужно выделение памяти, VM, графический backend. Карту можно повторно применять с bitmap или градиентом; независимо спроецированный контур задаёт покрытие.

```text
local point 25.00 25.00
horizon rejected
```

- [fvm_projective_paint_map_prepare и sample](../../../doc/FVM_PROJECTIVE_PAINT.ru.md): обратная карта и видимость.
- [fvm_scene3d_project_fill_path_device](../../../doc/FVM_SCENE3D_PROJECT_FILL_PATH_DEVICE.ru.md): проекция и отсечение контура.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_projective_paint_map_prepare` | function | [include/flashvm/projective_paint.h:33](../../../include/flashvm/projective_paint.h#L33) |
| `fvm_scene3d_project_fill_path_device` | function | [include/flashvm/scene3d.h:580](../../../include/flashvm/scene3d.h#L580) |
<!-- source-links:end -->
