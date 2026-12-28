# Круговой обмен PLY

[English](README.md) · [Подмножество формата](../../doc/PLY.ru.md) · [Исходник](main.c)

Читаем оригинальный цветной треугольник, записываем binary big-endian,
читаем снова и проверяем цвет, порядок индексов и независимые UV вершин/углов. Грань сохраняет ненормализованную нормаль (0,0,2) и независимый RGBA 90 80 70 60; они не заменяют цвета вершин. Также сохраняется отдельное направленное ребро 2 → 0 с RGBA 12 34 56 255. Ожидается U вершины 1 = 1 и U угла 1 = 2. Пересобрать клиентов с новыми структурами PLY. Без файлов и GPU.

```sh
mkdir -p build/modelio
(cd build/modelio && cmake ../../common/modelio)
cmake --build build/modelio --target modelio_ply_example
(cd build/modelio && ctest -R modelio_ply_example --output-on-failure)
```

API: [чтение](../../doc/modelio_ply_decode.ru.md), [запись](../../doc/modelio_ply_encode.ru.md),
[освобождение сетки](../../doc/modelio_ply_free.ru.md), [освобождение байтов](../../doc/modelio_ply_free_bytes.ru.md).
Аргумент лимита независимо ограничивает сетку и выходные байты.
Аргумент кодировки выбирает ASCII, LE или BE. Пример использует BE;
тестируются все три.
