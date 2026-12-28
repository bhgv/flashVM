# Триангуляция индексированного вогнутого OBJ

[English](README.md) · [Пример C99](main.c) · [API](../../doc/modelio_obj_triangulate.ru.md)

```sh
mkdir -p build/modelio
(cd build/modelio && cmake ../../common/modelio)
cmake --build build/modelio --target modelio_obj_triangulate_example
./build/modelio/modelio_obj_triangulate_example
```

1. [modelio_obj_decode](../../doc/OBJ.ru.md) читает исходную Г-образную грань из шести углов с лимитом 8192 байта.
2. [modelio_obj_triangulate](../../doc/modelio_obj_triangulate.ru.md) выделяет до 8192 байт выхода/рабочей памяти и до 100000 единиц работы. Получает четыре треугольника без разбиения веером и без изменения исходной грани.
3. Вывести для каждого треугольника номера исходной грани и углов с нуля. Рендерер может получить независимые атрибуты из заимствованной сетки и загрузить производную сетку, однако пример не создаёт графические ресурсы.
4. Освободить треугольники через [modelio_obj_triangles_free](../../doc/modelio_obj_triangulate.ru.md), затем исходник через [modelio_obj_free](../../doc/OBJ.ru.md).

Первая строка: `OBJ: 1 polygons -> 4 triangles`. Покрытие при обоих обходах и откат проверяет [C-тест](../../tests/obj_triangulate_test.c).
