# OBJ material lookup without a GPU

[Русский](README.ru.md) · [C99 example](main.c) · [MTL](../../doc/MTL.md)

```sh
mkdir -p build/modelio
(cd build/modelio && cmake ../../common/modelio)
cmake --build build/modelio --target modelio_mtl_example
./build/modelio/modelio_mtl_example
```

1. [modelio_obj_decode](../../doc/OBJ.md) parses a triangle and preserves usemtl.
2. [modelio_mtl_decode](../../doc/modelio_mtl_decode.md) parses an independent memory span within 8192 bytes.
3. [modelio_mtl_find](../../doc/modelio_mtl_find.md) compares exact name bytes and yields the unique material. Print Kd, opacity and opaque map_Kd.
4. [modelio_mtl_free](../../doc/modelio_mtl_free.md) and modelio_obj_free release both results.

Expected: Kd 0.750 0.250 0.125, opacity 0.500 and map_Kd textures/clay.png.
No resource loading; the host must validate and resolve any referenced files.

[Independent test](../../tests/mtl_test.c).
