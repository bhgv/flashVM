/* Copyright (c) 2026 bhgv
 * EN: Resolve an original polygon's material through exact OBJ name bytes.
 * RU: Найти материал исходного многоугольника по точным байтам имени OBJ.
 */
#include "modelio/obj.h" /* Indexed mesh / Индексная сетка. */
#include "modelio/mtl.h" /* Material library / Библиотека материалов. */
#include <stdio.h> /* Print values / Вывод значений. */
#include <stdlib.h> /* free for encoded text / free для текста. */


/* EN: Host-supplied stable spans, no VFS or GPU in the codec.
 * RU: Стабильные диапазоны хоста, без VFS и GPU в кодеке. */
int main(void)
{
    static const char obj[] = "mtllib example.mtl\nv 0 0 0\nv 1 0 0\nv 0 1 0\nusemtl red clay\nf 1 2 3\n"; /* Original face / Исходная грань. */
    static const char mtl[] = "newmtl red clay\nKd .75 .25 .125\nd .5\nmap_Kd -s 2 .5 -clamp on textures/clay.png\n"; /* Material / Материал. */
    modelio_obj_mesh *mesh = NULL; /* Owner result / Результат владельца. */
    modelio_mtl_library *lib = NULL; /* Separate result / Отдельный результат. */
    void *encoded = NULL; /* Owned export / Собственный экспорт. */
    size_t encoded_size = 0; /* Exact text bytes / Точная длина текста. */
    size_t index = 0; /* Resolved declaration / Найденное объявление. */
    const modelio_obj_directive *use; /* Borrowed metadata / Метаданные. */
    const modelio_mtl_material *mat; /* Borrowed material / Заимствованный материал. */
    modelio_mtl_span map; /* Opaque path / Непрозрачный путь. */
    const modelio_mtl_map_options *options; /* Borrowed metadata / Метаданные. */
    if (modelio_obj_decode(obj, sizeof(obj) - 1, 8192, &mesh) != MODELIO_OBJ_OK) {
        return 1; /* No result / Нет результата. */
    }
    if (modelio_mtl_decode(mtl, sizeof(mtl) - 1, 8192, &lib) != MODELIO_MTL_OK) {
        modelio_obj_free(mesh); /* Release the mesh / Освободить сетку. */
        return 1;
    }
    use = &mesh->directives[1]; /* usemtl, after mtllib / После mtllib. */
    if (modelio_mtl_find(lib, mesh->names + use->name_offset, use->name_size, &index) != MODELIO_MTL_OK) {
        modelio_mtl_free(lib); /* Release both / Освободить оба. */
        modelio_obj_free(mesh);
        return 1;
    }
    mat = &lib->materials[index]; /* Unique declaration / Однозначное объявление. */
    map = mat->maps[MODELIO_MTL_MAP_DIFFUSE]; /* Do not open it / Не открывать. */
    options = &mat->map_options[MODELIO_MTL_MAP_DIFFUSE]; /* Same slot, separate metadata / Тот же слот, отдельные метаданные. */
    printf("Kd %.3f %.3f %.3f, opacity %.3f\n", mat->diffuse[0], mat->diffuse[1], mat->diffuse[2], mat->opacity); /* Values / Значения. */
    printf("map_Kd %.*s\n", (int)map.size, lib->text + map.offset); /* Span from this tiny fixture / Диапазон примера. */
    if ((options->present & (MODELIO_MTL_OPT_SCALE | MODELIO_MTL_OPT_CLAMP)) ==
        (MODELIO_MTL_OPT_SCALE | MODELIO_MTL_OPT_CLAMP)) {
        printf("scale %.3f %.3f %.3f, clamp %s\n", options->scale[0], options->scale[1], options->scale[2],
            options->switches & MODELIO_MTL_OPT_CLAMP ? "on" : "off"); /* Only supplied fields / Только заданные поля. */
    }
    if (modelio_mtl_encode(lib, 8192, &encoded, &encoded_size) != MODELIO_MTL_OK) {
        modelio_mtl_free(lib); /* No partial output / Нет частичного вывода. */
        modelio_obj_free(mesh); /* Release the mesh / Освободить сетку. */
        return 1; /* Export failed / Экспорт не удался. */
    }
    if (fwrite(encoded, 1, encoded_size, stdout) != encoded_size) {
        free(encoded); /* Release successful codec allocation / Освободить вывод кодека. */
        modelio_mtl_free(lib); /* Release input library / Освободить библиотеку. */
        modelio_obj_free(mesh); /* Release mesh / Освободить сетку. */
        return 1; /* Host output failure / Ошибка вывода хоста. */
    }
    free(encoded); /* No NUL needed; free exact allocation / Без NUL; освободить. */
    modelio_mtl_free(lib); /* Invalidate borrowed materials / Освободить материалы. */
    modelio_obj_free(mesh); /* Release source polygons / Освободить многоугольники. */
    return 0;
}
