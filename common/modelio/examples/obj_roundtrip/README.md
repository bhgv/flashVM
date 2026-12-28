# Edit a polygon and export OBJ

[Русский](README.ru.md) · [C99 source](main.c) · [OBJ API](../../doc/OBJ.md)

1. Build the independent library from the repository root using CMake 3.10:

   ```sh
   mkdir -p build/modelio
   (cd build/modelio && cmake ../../common/modelio)
   cmake --build build/modelio --target modelio_obj_example
   ./build/modelio/modelio_obj_example
   ```

2. The example reads four positions, four UV records and a normal from a
   borrowed text source. The quad has four independently indexed corners.
   Negative position indices become zero-based in memory.
3. Edit the third position's X coordinate from 1 to 2. The UV and normal
   indices remain unchanged. No graphics resource exists here.
4. Encode within a 16 KiB limit and write the returned non-NUL bytes.
   Output starts with `OBJ: 4 positions, 4 UVs, 1 faces, 4 corners` followed
   by the canonical OBJ. The edited coordinate is 2.000000000e+00; the face
   retains four corners. A viewer must triangulate/upload it separately.
5. Release the byte buffer and mesh using the matching public functions.

The original mesh is generated as readable C text, never committed as .obj
(which would conflict with compiled object-file filtering). No MTL access
or renderer is required.
