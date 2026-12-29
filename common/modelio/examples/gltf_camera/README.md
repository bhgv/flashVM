# GLB camera projection example

[Русский](README.ru.md) · [C99 source](main.c) · [Camera API](../../doc/modelio_gltf_decode_camera.md)

The source encodes its original JSON-only GLB, selects the default scene, finds a camera by scene-node reference, copies its parameters and creates an infinite-far perspective matrix at a 16:9 viewport ratio. No binary input, window or GPU is needed.

From the repository root, using CMake 3.10:

```sh
mkdir -p build-modelio
cd build-modelio
cmake ../common/modelio
cmake --build . --target modelio_gltf_camera_example
ctest -V -R '^modelio_gltf_camera_example$'
```

A renderer would additionally invert the camera's world transform to obtain its view matrix and adapt the projection depth convention to the backend.
