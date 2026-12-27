# Индексированный треугольник AS3 без GPU (SWF13)

[English](README.md) · [Исходник](Stage3DDrawMovie.as) ·
[drawTriangles](../../../doc/AVM2_CONTEXT3D_DRAW_TRIANGLES.ru.md) ·
[Аналог C90](../../embedding/graphics_draw/README.ru.md)

Оригинальный фильм создаёт backbuffer 2x2, генерирует два шейдера MOV AGAL1,
загружает три clip-позиции и буфер индексов. Сначала рисует красный треугольник
на синем фоне; неверный второй треугольник следующего пакета должен отменить
даже первый корректный. После явного present и GC второе событие рисует
бирюзовый треугольник со смещения 3 с числом оставшихся треугольников по
умолчанию. Удалённый буфер отклоняется.

[Нативный раннер](../../../tests/avm2_stage3d_draw.cpp) читает реальные front
RGBA8 после каждого события: пиксель (0,0) красный, затем бирюзовый, остальные
три синие. Для допущенных профилей обязательны нативные входы JIT без fallback,
а не только trace.

Собрать по [инструкции ASC](../swf13_stage3d/README.ru.md), указав
FVM_RUFFLE_ASC_ROOT на подготовленные закреплённые исходники ASC.
Из каталога сборки CMake 3.10:

```sh
cmake --build . --target flashvm_tests_avm2_stage3d_draw
ctest -V -R '^flashvm_tests_avm2_stage3d_draw$'
```

Проверяются два режима оптимизации компилятора, SWF12/13, семь профилей,
интерпретатор и JIT. Эталон trace —
[Stage3DDrawMovie.trace.txt](Stage3DDrawMovie.trace.txt).
В Git нет бинарного SWF; без ASC тест явно пропускается.

[Изменения pipeline](../../../doc/AVM2_CONTEXT3D_PIPELINE.ru.md):
все грани и пустой scissor не рисуют; маска зелёного канала сохраняет синий фон.
