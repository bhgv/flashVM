# Пример метаданных материала GLB

[English](README.md) · [Исходник C99](main.c) · [API материала](../../doc/modelio_gltf_decode_material.ru.md)

Исходник собирает оригинальный GLB только с JSON, читает материал PBR ядра
и выводит коэффициенты. Бинарный вход, изображение, окно или GPU не нужны.

Из корня репозитория с CMake 3.10:

```sh
mkdir -p build-modelio
cd build-modelio
cmake ../common/modelio
cmake --build . --target modelio_gltf_material_example
ctest -V -R '^modelio_gltf_material_example$'
```

Для рендеринга также необходимы наборы UV, загрузка текстур хостом и шейдинг
metallic-roughness с обработкой alpha. Пример не создаёт рендерер.
