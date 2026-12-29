/* Copyright (c) 2026 bhgv
 * EN: Follow a texture's image index into an embedded read-only byte span.
 * RU: Перейти от индекса текстуры к встроенному срезу для чтения.
 */
#include "modelio/gltf.h"
#include <stdio.h>
#include <string.h>


/* EN: Demonstrate byte transport only with a textual placeholder.
 * RU: Продемонстрировать передачу байтов на текстовой заглушке. */
int main(void)
{
    const char json[] = "{\"asset\":{\"version\":\"2.0\"}," /* Core version / Версия ядра. */
        "\"buffers\":[{\"byteLength\":4}]," /* Four actual bytes / Четыре байта. */
        "\"bufferViews\":[{\"buffer\":0,\"byteLength\":4}]," /* Embedded range / Диапазон. */
        "\"images\":[{\"bufferView\":0,\"mimeType\":\"image/png\"}]," /* Declared type / Объявленный тип. */
        "\"textures\":[{\"source\":0}]}"; /* Texture selects image zero / Изображение ноль. */
    const char label[] = "demo"; /* Opaque bytes, no actual PNG / Байты-заглушка, без PNG. */
    void *bytes = NULL; /* Owner of the generated GLB / Владелец GLB. */
    size_t size = 0; /* Complete wire size / Размер контейнера. */
    modelio_gltf_texture texture; /* Metadata copy / Копия метаданных. */
    modelio_gltf_image_view view; /* Borrowed subrange / Заимствованный срез. */
    if (modelio_glb_encode(json, strlen(json), label, strlen(label), 65536, &bytes, &size) != MODELIO_GLB_OK) {
        return 1; /* No memory was published / Память не выдана. */
    } /* Keep bytes alive / Хранить bytes. */
    if (modelio_gltf_decode_texture(bytes, size, 0, 65536, &texture) != MODELIO_GLB_OK ||
        modelio_gltf_view_image(bytes, size, texture.image_index, 65536, &view) != MODELIO_GLB_OK) {
        modelio_glb_free_bytes(bytes); /* Release the backing GLB on failure / Освободить при отказе. */
        return 1; /* No validated span / Нет проверенного среза. */
    } /* Use view before release / Использовать срез до освобождения. */
    printf("encoded bytes=%lu: ", (unsigned long)view.size); /* Exact byte count / Точное число байтов. */
    fwrite(view.data, 1, view.size, stdout); /* Consume counted bytes / Читать байты по длине. */
    puts(""); /* Finish output / Конец вывода. */
    modelio_glb_free_bytes(bytes); /* View is now invalid / Срез теперь недействителен. */
    return 0; /* Demonstration succeeded / Успех. */
} /* End of example / Конец примера. */
