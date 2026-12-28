# Сжатые текстуры Stage3D из raw ATF

[English](README.md) · [AS3](Stage3DAtfMovie.as) · [API](../../../doc/AVM2_TEXTURE_UPLOAD_COMPRESSED_TEXTURE_FROM_BYTE_ARRAY.ru.md) · [AGAL](../../../doc/GRAPHICS_AGAL_TEXTURE.ru.md) · [Runner](../../../tests/avm2_stage3d_atf.cpp)

Пример создаёт ATF DXT1 из независимых байтов с префиксом, загружает 2D и cube, проверяет position/endian, семь ошибок (неверное смещение в async, заголовок, грани, обычный upload, RTT, несовместимый fs, корректный нативный v2 отклоняется в SWF13) и рисует зелёный прямоугольник. Затем загружает ETC1 без DXT на тот же токен и повторно рисует, ожидая RGBA(2,255,2,255). Runner проверяет все четыре пикселя 2×2, trace, GC и статистику движков AUTO/FP11.0.

Подготовить [ASC](../swf13_stage3d/README.ru.md), указать FVM_RUFFLE_ASC_ROOT; в каталоге сборки CMake:

```sh
cmake --build . --target flashvm_tests_avm2_stage3d_atf
ctest -V -R '^flashvm_tests_avm2_stage3d_atf$'
```

Ожидаемый [trace](Stage3DAtfMovie.trace.txt). ASC и CMake недоступны на текущем стенде; реально SWF не запускался. Нативный C90 путь проверен. Только raw ATF 3 (DXT1/ETC1/PVRTC1) в госте; DXT5 нативно, GPU-передача не реализована.

Третий кадр использует PVRTC-only 1×1 и синий цвет RGBA(0,0,255,255); runner проверяет present_id=3, позицию и endian двух PVRTC ByteArray.

Независимая async-регрессия (без SDK ASC): [тест](../../../tests/avm2_stage3d_atf_async.cpp) создаёт замыкание SWF13 и проверяет Event.TEXTURE_READY, шесть граней, порядок ready/error, снимок исходника, GC, потерю, dispose из callback и reload. Сборка и запуск:

```sh
cmake --build . --target flashvm_tests_avm2_stage3d_atf_async
ctest -V -R '^flashvm_tests_avm2_stage3d_atf_async$'
```

Пример ASC выше остаётся синхронным, кроме неверного async-допуска; это не исторический эталон async.
