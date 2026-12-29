# Пример проекции камеры GLB

[English](README.md) · [Исходник C99](main.c) · [API камер](../../doc/modelio_gltf_decode_camera.ru.md)

Пример кодирует оригинальный GLB только с JSON, выбирает сцену default, находит камеру по ссылке узла, копирует параметры и строит перспективу с бесконечной дальней плоскостью для viewport 16:9. Бинарный вход, окно и GPU не нужны.

Из корня репозитория с CMake 3.10:

```sh
mkdir -p build-modelio
cd build-modelio
cmake ../common/modelio
cmake --build . --target modelio_gltf_camera_example
ctest -V -R '^modelio_gltf_camera_example$'
```

Рендерер дополнительно должен обратить мировую матрицу камеры для получения view и адаптировать соглашение глубины проекции к backend.
