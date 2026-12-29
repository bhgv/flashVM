/* Copyright (c) 2026 bhgv
 * EN: Read core texture parameters without any graphics backend or image file.
 * RU: Прочитать параметры текстуры без графического бэкенда и файлов изображения.
 */
#include "modelio/gltf.h" /* Public GLB and metadata API / Общий API GLB и метаданных. */
#include <stdio.h> /* Print sampler parameters / Печать sampler. */
#include <string.h> /* Measure source JSON / Длина JSON. */
int main(void) /* Independent C99 program / Независимая программа C99. */
{
    /* Encode this original JSON, no committed binary model or image. / GLB из исходного JSON. */
    const char json[] = "{\"asset\":{\"version\":\"2.0\"},"
        "\"images\":[{\"uri\":\"not-loaded.png\"}],\"textures\":[{\"source\":0,\"sampler\":0}],"
        "\"samplers\":[{\"magFilter\":9729,\"minFilter\":9987,\"wrapS\":33071}]}";
    void *bytes = NULL; /* Owned temporary GLB / Владеющий временный GLB. */
    size_t size = 0; /* Byte length / Размер в байтах. */
    modelio_gltf_texture texture; /* Caller-owned metadata / Метаданные владельца. */
    if (modelio_glb_encode(json,strlen(json),NULL,0,65536,&bytes,&size)!=MODELIO_GLB_OK) { /* Encode / Кодировать. */
        return 1; /* No result on error / При ошибке нет результата. */
    } /* GLB owns its memory / GLB владеет памятью. */
    if (modelio_gltf_decode_texture(bytes,size,0,65536,&texture)!=MODELIO_GLB_OK) { /* Parse texture 0 / Разбор текстуры 0. */
        modelio_glb_free_bytes(bytes); /* Release the GLB / Освободить GLB. */
        return 1; /* Metadata error / Ошибка метаданных. */
    } /* Metadata is now independent / Метаданные теперь независимы. */
    modelio_glb_free_bytes(bytes); /* Release before using metadata / Освободить до чтения метаданных. */
    printf("image=%lu sampler=%lu mag=%d min=%d wrapS=%d wrapT=%d\n", /* Display core values / Печать значений ядра. */
        (unsigned long)texture.image_index,(unsigned long)texture.sampler_index, /* References / Ссылки. */
        (int)texture.mag_filter,(int)texture.min_filter,(int)texture.wrap_s,(int)texture.wrap_t); /* Filtering/wrapping / Выборка. */
    return texture.wrap_t==MODELIO_GLTF_WRAP_REPEAT ? 0 : 1; /* Verify default / Проверить default. */
} /* End of independent example / Конец примера. */
