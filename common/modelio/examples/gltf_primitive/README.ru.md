# Извлечение одного встроенного треугольника glTF

[English](README.md) · [ModelIO](../../README.ru.md) · [Договор glTF](../../doc/GLTF.ru.md) · [Код](main.c)

Автономная сборка из корня репозитория (C99 и CMake 3.10):

```sh
mkdir -p build/modelio
(cd build/modelio && cmake ../../common/modelio)
cmake --build build/modelio --target modelio_gltf_example
./build/modelio/modelio_gltf_example
```

Пример задаёт три XYZ исходными байтами binary32 LE, записывает GLB с лимитом 4096 байт, извлекает сетку 0/примитив 0 с бюджетом живых выделений 65536 байт, освобождает GLB и выводит три вершины, один треугольник и сгенерированные индексы 0,1,2. Затем освобождает владеющую сетку. Без внешних файлов, GPU и вычисления сцены.

API: [modelio_glb_encode](../../doc/modelio_glb_encode.ru.md), [modelio_gltf_decode_primitive](../../doc/modelio_gltf_decode_primitive.ru.md), [modelio_glb_free_bytes](../../doc/modelio_glb_free_bytes.ru.md), [modelio_gltf_free](../../doc/modelio_gltf_free.ru.md).
