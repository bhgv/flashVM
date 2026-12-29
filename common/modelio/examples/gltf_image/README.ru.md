# Байты встроенного изображения GLB

[English](README.md) · [Справка](../../doc/modelio_gltf_view_image.ru.md)

Выполните из каталога ModelIO на CMake 3.10 или новее.

```sh
mkdir -p build && cd build
cmake ..
cmake --build . --target modelio_gltf_image_example
./modelio_gltf_image_example
```

Ожидаемый вывод — `encoded bytes=4: demo`. Исходник генерирует GLB из JSON и четырёхбайтовой текстовой заглушки кодированных данных изображения. Получите метаданные текстуры, найдите изображение 0, обработайте только его объявленные байты и затем освободите контейнер. Для визуализации нужен настоящий PNG/JPEG и отдельное декодирование.
