/* Copyright (c) 2026 bhgv
 * EN/RU: Independent GLB wire, JSON, bounds and rollback tests / Проверки GLB, JSON, лимитов и отката.
 */
#include "modelio/glb.h"
#include "modelio/gltf_embedded.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* EN/RU: Report an explicit test failure / Явно сообщить об ошибке теста. */
#define CHECK(expr) do { \
    if (!(expr)) { \
        fprintf(stderr, "GLB:%d: %s\n", __LINE__, #expr); \
        exit(EXIT_FAILURE); \
    } \
} while (0)

/* EN/RU: Independently authored 36-byte GLB (JSON {}, three BIN bytes + pad).
 * Независимо заданный GLB из 36 байтов. */
static const unsigned char wire[] = {
    'g','l','T','F', 2,0,0,0, 36,0,0,0,
    4,0,0,0, 'J','S','O','N', '{','}',' ',' ',
    4,0,0,0, 'B','I','N',0, 7,8,9,0
};


/* EN: p/n provide probe bytes, expected is the failure code. Exit if output changed.
 * RU: p/n — байты проверки, expected — код отказа. Выход при изменении результата. */
static void reject(const void *p, size_t n, modelio_glb_status expected)
{
    modelio_glb_info info;
    unsigned char before[sizeof info];
    memset(&info, 0x5a, sizeof info);
    memcpy(before, &info, sizeof info);
    CHECK(modelio_glb_probe(p, n, &info) == expected);
    CHECK(!memcmp(before, &info, sizeof info));
}


/* EN/RU: Check framing, padding, known/unknown chunk ordering / Проверка структуры и порядка чанков. */
static void framing(void)
{
    modelio_glb_info info;
    unsigned char bytes[52];
    size_t i;
    CHECK(modelio_glb_probe(wire, sizeof wire, &info) == MODELIO_GLB_OK);
    CHECK(info.json_offset == 20 && info.json_size == 4 &&
           info.has_bin && info.bin_offset == 32 && info.bin_size == 4 &&
           !info.unknown_chunks);
    for (i = 0; i < sizeof wire; ++i) {
        reject(wire, i, MODELIO_GLB_MALFORMED);
    }
    memcpy(bytes, wire, sizeof wire);
    bytes[sizeof wire] = 0;
    reject(bytes, sizeof wire + 1, MODELIO_GLB_MALFORMED);
    bytes[0] = 0;
    reject(bytes, sizeof wire, MODELIO_GLB_MALFORMED);
    memcpy(bytes, wire, sizeof wire);
    bytes[4] = 1;
    reject(bytes, sizeof wire, MODELIO_GLB_UNSUPPORTED);
    bytes[4] = 2;
    bytes[12] = 3;
    reject(bytes, sizeof wire, MODELIO_GLB_MALFORMED);
    bytes[12] = 4;
    bytes[24] = 8;
    reject(bytes, sizeof wire, MODELIO_GLB_MALFORMED);
    bytes[24] = 4;
    bytes[23] = 0;
    reject(bytes, sizeof wire, MODELIO_GLB_MALFORMED);
    memcpy(bytes, wire, sizeof wire);
    bytes[8] = 52;
    memcpy(bytes + 36, "\0\0\0\0NEW1\0\0\0\0NEW2", 16);
    CHECK(modelio_glb_probe(bytes, 52, &info) == MODELIO_GLB_OK);
    CHECK(info.unknown_chunks == 2 && info.has_bin);
    memcpy(bytes + 28, "EXT1", 4);
    CHECK(modelio_glb_probe(bytes, 52, &info) == MODELIO_GLB_OK);
    CHECK(info.unknown_chunks == 3 && !info.has_bin && !info.bin_offset && !info.bin_size);
    memcpy(bytes + 40, "BIN\0", 4);
    reject(bytes, 52, MODELIO_GLB_MALFORMED);
    memcpy(bytes + 28, "BIN\0", 4);
    reject(bytes, 52, MODELIO_GLB_MALFORMED);
    memcpy(bytes + 40, "JSON", 4);
    reject(bytes, 52, MODELIO_GLB_MALFORMED);
    memcpy(bytes + 16, "EXT0", 4);
    reject(bytes, 52, MODELIO_GLB_MALFORMED);
    memcpy(bytes, wire, sizeof wire);
    bytes[8] = 24;
    CHECK(modelio_glb_probe(bytes, 24, &info) == MODELIO_GLB_OK);
    CHECK(!info.has_bin && !info.bin_offset && !info.bin_size);
    bytes[8] = 12;
    reject(bytes, 12, MODELIO_GLB_MALFORMED);
    bytes[8] = 28;
    reject(bytes, 28, MODELIO_GLB_MALFORMED); /* Truncated chunk header. */
    reject(NULL, 0, MODELIO_GLB_ARGUMENT);
    CHECK(modelio_glb_probe(wire, sizeof wire, NULL) == MODELIO_GLB_ARGUMENT);
#if SIZE_MAX > UINT32_MAX
    reject(wire, (size_t)UINT32_MAX + 1, MODELIO_GLB_LIMIT);
#endif
}


/* EN: p/n provide JSON bytes, expected is the failure code; exit on mismatch.
 * RU: p/n — байты JSON, expected — код отказа; выход при несовпадении. */
static void bad_json(const void *p, size_t n, modelio_glb_status expected)
{
    char dummy;
    void *result = &dummy;
    size_t length = 111;
    CHECK(modelio_glb_encode(p, n, NULL, 0, SIZE_MAX, &result, &length) == expected);
    CHECK(result == &dummy && length == 111);
}


/* EN/RU: Complete syntax, Unicode and depth boundaries / Синтаксис, Unicode и предел глубины. */
static void json(void)
{
    static const char *invalid[] = {
        "", "[]", "true", "{", "{\"a\"}", "{a:0}", "{\"a\":}",
        "{\"a\":1,}", "{\"a\":[1,]}", "{\"a\":01}", "{\"a\":-}",
        "{\"a\":+1}", "{\"a\": .2}", "{\"a\":1.}", "{\"a\":1e-}",
        "{\"a\":1 2}", "{\"a\":TRUE}", "{\"a\":nullx}", "{}{}",
        "{\"a\":\"\\x\"}", "{\"a\":\"\\u12x4\"}", "{\"a\":\"\\ud800\"}",
        "{\"a\":\"\\udc00\"}", "{\"a\":\"\\ud800\\u0041\"}",
        "{\"a\":\"\n\"}", "{\"a\":\"\xc0\x80\"}", "{\"a\":\"\xed\xa0\x80\"}",
        "{\"a\":\"\xf4\x90\x80\x80\"}", "{\"a\":\"\xe2\"}",
        "{\"a\":\"\xf0\x80\x80\x80\"}", "\xef\xbb\xbf{}"
    };
    static const char valid[] =
        " \r\t\n{\"assets\":[true,false,null,-0,1.25e-9,1E+3,0.0,{},[],"
        "\"\\\"\\\\\\/\\b\\f\\n\\r\\t\\u0041\\uD83D\\uDE00"
        "\xc2\xa0\xe2\x82\xac\xf0\x9f\x98\x80\"]}\r\n";
    char depth[2 * MODELIO_GLB_JSON_DEPTH + 32];
    size_t i, n, result_size;
    void *result;
    modelio_glb_info info;
    for (i = 0; i < sizeof invalid / sizeof invalid[0]; ++i) {
        bad_json(invalid[i], strlen(invalid[i]), MODELIO_GLB_MALFORMED);
    }
    bad_json("{}\0", 3, MODELIO_GLB_MALFORMED);
    CHECK(modelio_glb_encode(valid, sizeof valid - 1, NULL, 0, SIZE_MAX,
                              &result, &result_size) == MODELIO_GLB_OK);
    CHECK(modelio_glb_probe(result, result_size, &info) == MODELIO_GLB_OK);
    CHECK(info.json_size >= sizeof valid - 1);
    modelio_glb_free_bytes(result);
    for (i = MODELIO_GLB_JSON_DEPTH - 1; i <= MODELIO_GLB_JSON_DEPTH; ++i) {
        memcpy(depth, "{\"x\":", 5);
        memset(depth + 5, '[', i);
        memset(depth + 5 + i, ']', i);
        n = 5 + 2 * i;
        depth[n++] = '}';
        if (i == MODELIO_GLB_JSON_DEPTH) {
            bad_json(depth, n, MODELIO_GLB_LIMIT);
        } else {
            CHECK(modelio_glb_encode(depth, n, NULL, 0, SIZE_MAX, &result,
                &result_size) == MODELIO_GLB_OK);
            CHECK(modelio_glb_probe(result, result_size, &info) == MODELIO_GLB_OK);
            modelio_glb_free_bytes(result);
        }
    }
}


/* EN/RU: Canonical output, limits and round-trip / Каноническая запись, лимиты и повторное чтение. */
static void encode(void)
{
    static const unsigned char bin[] = {7,8,9};
    unsigned char dummy;
    void *result = &dummy;
    size_t n = 99;
    modelio_glb_info info;
    CHECK(modelio_glb_encode("{}", 2, bin, sizeof bin, sizeof wire - 1,
                              &result, &n) == MODELIO_GLB_LIMIT);
    CHECK(result == &dummy && n == 99);
    CHECK(modelio_glb_encode("{}", SIZE_MAX, NULL, 0, SIZE_MAX,
                              &result, &n) == MODELIO_GLB_LIMIT);
    CHECK(modelio_glb_encode("{}", 2, bin, SIZE_MAX, SIZE_MAX,
                              &result, &n) == MODELIO_GLB_LIMIT);
    CHECK(modelio_glb_encode("{}", 2, NULL, 1, SIZE_MAX,
                              &result, &n) == MODELIO_GLB_ARGUMENT);
    CHECK(result == &dummy && n == 99);
    CHECK(modelio_glb_encode("{}", 2, bin, sizeof bin, sizeof wire,
                              &result, &n) == MODELIO_GLB_OK);
    CHECK(n == sizeof wire && !memcmp(result, wire, n));
    modelio_glb_free_bytes(result);
    CHECK(modelio_glb_encode("{}", 2, &dummy, 0, 32, &result, &n) == MODELIO_GLB_OK);
    CHECK(n == 32 && modelio_glb_probe(result, n, &info) == MODELIO_GLB_OK);
    CHECK(info.has_bin && info.bin_offset == 32 && !info.bin_size);
    modelio_glb_free_bytes(result);
    CHECK(modelio_glb_encode("{}", 2, NULL, 0, 24, &result, &n) == MODELIO_GLB_OK);
    CHECK(n == 24 && modelio_glb_probe(result, n, &info) == MODELIO_GLB_OK);
    CHECK(!info.has_bin && !info.bin_offset);
    modelio_glb_free_bytes(result);
    modelio_glb_free_bytes(NULL);
}


/* EN: Inspect object members structurally and keep the JSON suffix intact.
 * RU: Учитывать структуру полей, проверить сохранение конца объекта JSON. */
static void embedded(void)
{
    static const char *valid[] = {
        "{\"buffers\":[{\"uri\":\"data:application/octet-stream;base64,AQID\",\"byteLength\":3}]}",
        "{\"buffers\":[{\"byteLength\":3,\"uri\":\"data:application/gltf-buffer;base64,AQID\"}]}",
        "{\"buffers\":[{\"byteLength\":3,\"uri\":\"data:application/gltf-buffer;base64,AQID\",\"extras\":{\"uri\":0}}]}"};
    static const char *invalid[] = {
        "{\"buffers\":[{\"uri\":\"../mesh.bin\",\"byteLength\":3}]}",
        "{\"buffers\":[{\"uri\":\"https://invalid/mesh.bin\",\"byteLength\":3}]}",
        "{\"extras\":{\"buffers\":[{\"uri\":\"data:application/gltf-buffer;base64,AQID\",\"byteLength\":3}]}}",
        "{\"buffers\":[{\"uri\":\"data:application/gltf-buffer;base64,AQID\",\"byteLength\":3},{}]}",
        "{\"buffers\":[{\"uri\":\"data:application/gltf-buffer;base64,AQID\",\"byteLength\":3}],\"buffers\":[]}",
        "{\"buffers\":[{\"uri\":\"data:application/gltf-buffer;base64,AQID\",\"byteLength\":3,\"byteLength\":4}]}",
        "{\"buffers\":[{\"uri\":\"data:application/gltf-buffer;base64,AQID\",\"byteLength\":18446744073709551616}]}",
        "{\"buffers\":[{\"uri\":\"data:application/gltf-buffer;base64,AQID\",\"byteLength\":3.0}]}",
        "{\"buffers\":["};
    modelio_gltf_embedded_info info;
    size_t i;
    for (i = 0; i < sizeof(valid)/sizeof(valid[0]); ++i) {
        char json[128];
        const char *expected = i < 2 ? "{\"buffers\":[{\"byteLength\":3}]}" :
            "{\"buffers\":[{\"byteLength\":3,\"extras\":{\"uri\":0}}]}";
        CHECK(modelio_gltf_embedded_buffer(valid[i],strlen(valid[i]),&info) == MODELIO_GLB_OK);
        CHECK(info.length == 4 && info.byte_length == 3 && !memcmp(valid[i]+info.offset,"AQID",4));
        CHECK(info.first < info.after && info.after <= strlen(valid[i]) && strlen(valid[i]) < sizeof(json));
        memcpy(json,valid[i],info.first);
        memcpy(json+info.first,valid[i]+info.after,strlen(valid[i])-info.after+1);
        CHECK(!strcmp(json,expected));
    }
    for (i = 0; i < sizeof(invalid)/sizeof(invalid[0]); ++i) {
        modelio_gltf_embedded_info old = info;
        CHECK(modelio_gltf_embedded_buffer(invalid[i],strlen(invalid[i]),&info) != MODELIO_GLB_OK);
        CHECK(info.first == old.first && info.after == old.after && info.offset == old.offset &&
            info.length == old.length && info.byte_length == old.byte_length);
    }
}


/* EN/RU: Run deterministic GLB tests / Запустить детерминированные тесты GLB. */
int main(void)
{
    embedded();
    framing();
    json();
    encode();
    puts("ModelIO GLB wire, JSON, bounds and rollback OK");
    return 0;
}
