# Поиск материала OBJ без GPU

[English](README.md) · [Пример C99](main.c) · [MTL](../../doc/MTL.ru.md)

```sh
mkdir -p build/modelio
(cd build/modelio && cmake ../../common/modelio)
cmake --build build/modelio --target modelio_mtl_example
./build/modelio/modelio_mtl_example
```

1. [modelio_obj_decode](../../doc/OBJ.ru.md) читает треугольник и сохраняет usemtl.
2. [modelio_mtl_decode](../../doc/modelio_mtl_decode.ru.md) разбирает независимый диапазон с лимитом 8192 байт.
3. [modelio_mtl_find](../../doc/modelio_mtl_find.ru.md) сравнивает точные байты имени и находит однозначный материал. Выводятся Kd, opacity и непрозрачный map_Kd; затем отдельные метаданные map_options. Сначала проверяются маски present и switches.
4. После вывода свойств [modelio_mtl_encode](../../doc/modelio_mtl_encode.ru.md) выделяет не более 8192 байтов, возвращает точную длину и буфер без NUL. fwrite выводит канонический MTL, начинающийся с # ModelIO MTL и newmtl red clay. Проверить длину записи, освободить буфер через free; затем освободить MTL и OBJ. Ошибки кодека не публикуют частичный результат, ошибки fwrite обрабатывает хост.
5. [modelio_mtl_free](../../doc/modelio_mtl_free.ru.md) и modelio_obj_free освобождают оба результата.

Ожидается: Kd 0.750 0.250 0.125, opacity 0.500 и map_Kd textures/clay.png, затем scale 2.000 0.500 1.000, clamp on.
Никакой загрузки ресурсов; хост проверяет и разрешает ссылку на файл.

[Независимый тест](../../tests/mtl_test.c).
