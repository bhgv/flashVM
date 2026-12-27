# Загрузка геометрии Stage3D

[English](README.md) · [API](../../../doc/AVM2_STAGE3D_BUFFERS.ru.md) · [Туториал нативных буферов](../../embedding/graphics_buffers/README.ru.md)

[Класс документа](Stage3DBuffers.as) загружает данные треугольника в реальное хранилище CPU-устройства. Вызов рисования намеренно отсутствует до реализации шейдеров и pipeline.

## Сборка и запуск

Из корня репозитория с CMake 3.10, Ninja, Java, Python 3 и закреплённым ASC SDK:

```sh
ROOT="$PWD"
ASC_DIR="$ROOT/flashVM/tests/fixtures/avm2/swf10"
RUFFLE=$(PYTHONPATH="$ASC_DIR" python3 -c 'from prepare_asc import prepare; print(prepare(None))')
mkdir -p build-stage3d-buffers
cd build-stage3d-buffers
cmake -G Ninja "$ROOT/flashVM" \
  -DFVM_DEFS_FILE="$ROOT/flashVM/cmake/profiles/minimal-jit.defs" \
  -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_DESKTOP_FRONTEND=OFF \
  -DFVM_BUILD_TESTS=ON -DFVM_RUFFLE_ASC_ROOT="$RUFFLE"
cmake --build . --target flashvm_tests_avm2_stage3d_buffers
ctest -V -R '^flashvm_tests_avm2_stage3d_buffers$'
```

SWF и ABC генерируются только в сборочных/временных каталогах.

## Разбор примера

1. После CONTEXT3D_CREATE настраиваем цветовой буфер 4 × 3, выделяем три вершины по две компоненты и три индекса. Вершина занимает восемь байт, индекс — два.
2. Загружаем типизированные векторы, затем заменяем вершину и индекс из отдельных ByteArray с явными смещениями. Позиция ByteArray не изменяется.
3. Неверный диапазон назначения и короткий источник вызывают RangeError до записи. Нативный хост видит три буфера (включая временный), 142 логических байта.
4. Дважды удаляем один буфер, обнуляем ссылку на временный, хост выполняет GC. Остаются один буфер и 120 байт с двумя поверхностями RGBA8 4 × 3.
5. Удаляем контекст с пересозданием. Старые ссылки не загружают данные даже после выделения нового устройства. Удаление прежнего буфера не повреждает новый.
6. Удаляем последний контекст без пересоздания. [Эталон trace](Stage3DBuffers.trace.txt) и [раннер хоста](../../../tests/avm2_stage3d_buffers.cpp) проверяют оба движка и допуск FP11.0.

Шейдеры, привязки атрибутов вершин и рисование здесь отсутствуют. Данными владеет общий графический C API; это не измерение быстродействия GPU.
