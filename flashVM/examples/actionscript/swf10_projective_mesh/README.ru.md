# Проецируемые bitmap-треугольники: Matrix3D и UV

Со штатным компилятором соберите `flashvm_tests_avm2_timeline` и `flashvm_tests_avm2_graphics_projective_mesh_render`. В каталоге сборки выполните `ctest -R "projective_mesh|as3_vector_calls" --output-on-failure`. В [MeshCamera](MeshCamera.as) локальные веса UVT сочетаются с глубиной камеры. [VectorCalls](VectorCalls.as) показывает однократное вычисление, тождество, беззнаковое преобразование и обращение по индексу сразу после вызова. Для преобразования нужны один тип элемента и один операнд. До поддержки параметризованных аннотаций храните векторы в локальных переменных типа Object.

[English](README.md) · [Исходник](GraphicsProjectiveMeshTutorial.as) · [C API проекции](../../../doc/FVM_GRAPHICS_MESH_PROJECT_DEVICE.ru.md)

Урок рисует четырёхцветный bitmap 2 × 2 на наклонном квадрате. Глубина растёт с локальным x; правое ребро уменьшается на экране, текстура остаётся привязана к локальным треугольникам.

## Сборка и запуск

Из корня репозитория, с ASC фиксированной версии и Java по инструкции [геометрии SWF10](../swf10_geometry/README.ru.md).

```sh
cmake -S flashVM -B build-r04 -G Ninja -DFVM_DEFS_FILE="$PWD/flashVM/cmake/profiles/player-images.defs" -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_EXAMPLES=OFF
cmake --build build-r04 --target flashvm_tests_avm2_timeline flashvm_tests_avm2_graphics_projective_mesh_render
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc --runner build-r04/flashvm_tests_avm2_timeline flashVM/examples/actionscript/swf10_projective_mesh/GraphicsProjectiveMeshTutorial.as
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc --runner build-r04/flashvm_tests_avm2_graphics_projective_mesh_render flashVM/tests/fixtures/avm2/graphics_projective_mesh/GraphicsProjectiveMeshMovie.as
```

1. Создать четыре текселя через BitmapData.setPixel.
2. Задать фокус и центр проекции; Matrix3D увеличивает z на 2,5 единицы на локальную единицу x.
3. Нарисовать два индексированных треугольника с четырьмя нормированными UV-парами. Обратную глубину вручную считать в AS3 не нужно.
4. Timeline сверяет [trace](GraphicsProjectiveMeshTutorial.trace.txt); независимый fixture проверяет пиксели, UVT, viewport, near-отсечение, маску и независимый вывод интерпретатором/JIT.

| API | Назначение |
|---|---|
| [Graphics.drawTriangles](../../../doc/AVM2_GRAPHICS_DRAWTRIANGLES.ru.md) | Индексированные треугольники и UV/UVT. |
| [Пространственная отрисовка сцены](../../../doc/AVM2_SPATIAL_RENDER.ru.md) | Matrix3D/камера и проекция. |
| [fvm_graphics_mesh_project_device](../../../doc/FVM_GRAPHICS_MESH_PROJECT_DEVICE.ru.md) | Общий C ABI отсечения и интерполяции. |

Обычный display list SWF 10, не Stage3D GPU. Ближайшая выборка выбрана специально; near plane и AA физического Flash не сертифицированы.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_mesh_project_device` | function | [include/flashvm/graphics_mesh.h:121](../../../include/flashvm/graphics_mesh.h#L121) |
<!-- source-links:end -->
