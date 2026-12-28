# Многовыборочная backbuffer Context3D в AS3

[English](README.md) · [Фильм](Stage3DMultisampleMovie.as) ·
[configureBackBuffer](../../../doc/AVM2_CONTEXT3D_CONFIGURE_BACK_BUFFER.ru.md) ·
[Глубина](../../../doc/AVM2_CONTEXT3D_DEPTH.ru.md) · [Stencil](../../../doc/AVM2_CONTEXT3D_STENCIL.ru.md) ·
[Нативный аналог](../../embedding/graphics_multisample/README.ru.md)

SWF13 из исходников запрашивает три отложенных события. В каждом
настраивает 2x2 с 2x, 4x, затем 8x пробами; отклоняет 1 и 16 без
изменения размера. Создаёт два дополняющих треугольника с разной глубиной
и stencil reference. Рисует красный на синем, сверяет частичное покрытие
в BitmapData, отклоняет пакет с одним неверным индексом, проверяет
сохранение разрешённой картинки, затем рисует зелёный и повторяет два draw
в независимой [RTT](../../../doc/AVM2_CONTEXT3D_SET_RENDER_TO_TEXTURE.ru.md),
отклоняет число 3, возвращается к сохранённой backbuffer и вызывает present.
[Runner](../../../tests/avm2_stage3d_multisample.cpp) независимо от trace
сверяет четыре пикселя front и все нативные пробы depth/stencil после
каждого события владельца и явного GC.

Подготовить закреплённый [ASC toolchain](../swf13_stage3d/README.ru.md),
настроить FVM_RUFFLE_ASC_ROOT, затем в каталоге сборки CMake:

```sh
cmake --build . --target flashvm_tests_avm2_stage3d_multisample
ctest -V -R '^flashvm_tests_avm2_stage3d_multisample$'
```

Runner использует AUTO и FP11.0, интерпретатор и нативный JIT при наличии;
драйвер компилятора исходников выполняет оптимизированную и обычную сборки.
[Эталон trace](Stage3DMultisampleMovie.trace.txt). Готовый SWF не добавляется.
Без ASC тест явно пропускается; исполнение SWF в этом этапе не заявлено.
