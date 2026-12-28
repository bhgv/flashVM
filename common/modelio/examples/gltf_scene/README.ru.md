# Извлечение иерархии статической GLB-сцены

[English](README.md) · [ModelIO](../../README.ru.md) · [API сцены](../../doc/modelio_gltf_decode_scene.ru.md) · [Исходник](main.c)

Автономная сборка из корня репозитория (C99 и CMake 3.10):

```sh
mkdir -p build/modelio
(cd build/modelio && cmake ../../common/modelio)
cmake --build build/modelio --target modelio_gltf_scene_example
./build/modelio/modelio_gltf_scene_example
```

1. Собственный JSON двух узлов: родитель с переносом (2,0,0), ребёнок с (0,3,0). Сцена содержит родителя 0 и объявляет сцену 0 default.
2. Запись GLB в памяти с пределом 4096 байт, без BIN (вершины не нужны).
3. NO_INDEX выбирает объявленную default, бюджет выделений 65536 байт. Результат владеет метаданными, поэтому исходный GLB сразу освобождается. Проверяем статус до чтения узлов.
4. Обход в ширину; мировые переносы в индексах 12, 13, 14 матрицы по столбцам. Здесь преобразование родителя складывает переносы.
5. Освобождение результата; файлы, GPU, внешний буфер и VM не нужны.

Ожидаемый вывод:

```text
node 0: world translation 2.0 0.0 0.0
node 1: world translation 2.0 3.0 0.0
```

API: [modelio_glb_encode](../../doc/modelio_glb_encode.ru.md), [modelio_gltf_decode_scene](../../doc/modelio_gltf_decode_scene.ru.md), [modelio_glb_free_bytes](../../doc/modelio_glb_free_bytes.ru.md), [modelio_gltf_scene_free](../../doc/modelio_gltf_scene_free.ru.md). Для геометрии используйте [извлечение примитива](../../doc/modelio_gltf_decode_primitive.ru.md).
