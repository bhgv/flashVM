# Triangulate an indexed concave OBJ polygon

[Русский](README.ru.md) · [C99 example](main.c) · [API](../../doc/modelio_obj_triangulate.md)

```sh
mkdir -p build/modelio
(cd build/modelio && cmake ../../common/modelio)
cmake --build build/modelio --target modelio_obj_triangulate_example
./build/modelio/modelio_obj_triangulate_example
```

1. [modelio_obj_decode](../../doc/OBJ.md) reads one original six-corner L-shaped face within 8192 bytes.
2. [modelio_obj_triangulate](../../doc/modelio_obj_triangulate.md) uses at most 8192 bytes of output/scratch and 100000 work units. It derives four triangles; no convex-only fan and no modification to the source polygon.
3. Print each triangle's original face and corner indices (zero-based). A renderer can use them to fetch all independent attributes from the borrowed mesh and upload a derived mesh. The example creates no graphics resources.
4. Release triangles with [modelio_obj_triangles_free](../../doc/modelio_obj_triangulate.md), then the original with [modelio_obj_free](../../doc/OBJ.md).

Expected first line: `OBJ: 1 polygons -> 4 triangles`. The two-winding coverage and rollback checks are in [the C test](../../tests/obj_triangulate_test.c).
