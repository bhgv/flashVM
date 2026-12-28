# Экспорт индексированной треугольной сетки в GLB 2.0

[English](README.md) · [ModelIO](../../README.ru.md) · [Договор glTF](../../doc/GLTF.ru.md) · [Код](main.c)

Автономная сборка из корня репозитория (C99, CMake 3.10):

```sh
mkdir -p build/modelio
(cd build/modelio && cmake ../../common/modelio)
cmake --build build/modelio --target modelio_gltf_write_example
./build/modelio/modelio_gltf_write_example
```

Пример задаёт три XYZ, единичные нормали, UV и тройку индексов. Экспорт с точным пределом выхода 4096 байт; writer создаёт локальную сцену с одним узлом и одним индексированным примитивом, используя U8. Декодируем примитив 0 с бюджетом выделений 65536 байт, освобождаем GLB и выводим числа. Освобождаем владеющую прочитанную сетку; исходные массивы остаются на стеке вызывающего. Без файлов, GPU, внешних ресурсов и исходного пакета модели.

API: [modelio_gltf_encode_mesh](../../doc/modelio_gltf_encode_mesh.ru.md), [modelio_gltf_decode_primitive](../../doc/modelio_gltf_decode_primitive.ru.md), [modelio_glb_free_bytes](../../doc/modelio_glb_free_bytes.ru.md), [modelio_gltf_free](../../doc/modelio_gltf_free.ru.md).
