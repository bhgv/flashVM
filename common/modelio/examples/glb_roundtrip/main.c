/* Copyright (c) 2026 bhgv
 * EN/RU: Original minimal GLB asset / Оригинальный минимальный GLB.
 */
#include "modelio/glb.h" /* GLB memory API / API контейнера. */
#include <stdio.h>       /* Host output / Вывод хоста. */
#include <string.h>      /* Span comparison / Сравнение диапазонов. */


/* EN/RU: Encode, inspect ranges and release, return process status /
 * Записать, проверить диапазоны и освободить, вернуть статус процесса. */
int main(void)
{ /* Begin program / Начало. */
    static const char json[] = /* Original minimal asset / Исходная модель. */
        "{\"asset\":{\"version\":\"2.0\"},\"buffers\":[{\"byteLength\":3}]}"; /* Buffer size / Размер буфера. */
    static const unsigned char payload[] = {10,20,30}; /* Original bytes / Исходные байты. */
    void *bytes; /* Owned container on success / Собственный контейнер при успехе. */
    size_t size; /* Exact allocated length / Точная длина выделения. */
    modelio_glb_info info; /* Borrowed offsets, not new buffers / Смещения, не новые буферы. */
    int success; /* Round-trip result / Результат проверки. */
    if (modelio_glb_encode(json, sizeof json - 1, payload, sizeof payload, /* Exclude NUL / Без NUL. */
                           1024, &bytes, &size) != MODELIO_GLB_OK) { /* Exact output cap / Лимит. */
        return 1; /* No owned output on failure / При ошибке нет результата. */
    } /* End error branch / Конец обработки ошибки. */
    success = modelio_glb_probe(bytes, size, &info) == MODELIO_GLB_OK && /* Validate complete container / Проверить контейнер. */
        info.has_bin && info.bin_size == 4 && /* Three bytes plus pad / Три байта и дополнение. */
        !memcmp((const unsigned char *)bytes + info.json_offset, json, sizeof json - 1) && /* Compare JSON / Сравнить JSON. */
        !memcmp((const unsigned char *)bytes + info.bin_offset, payload, sizeof payload); /* Compare BIN / Сравнить BIN. */
    if (success) { /* Only use validated offsets / Только проверенные смещения. */
        printf("GLB %lu bytes, JSON %lu, BIN %lu\n", /* Report lengths / Вывести размеры. */
            (unsigned long)size, (unsigned long)info.json_size, (unsigned long)info.bin_size); /* Small fixture / Малый пример. */
    } /* End report / Конец отчёта. */
    modelio_glb_free_bytes(bytes); /* Release once; spans invalid / Освободить, смещения недействительны. */
    return success ? 0 : 1; /* Process status / Статус процесса. */
} /* End program / Конец. */
