/* Copyright (c) 2026 bhgv
 * EN: Verify typed PBJ descriptors and exact metadata bits from built records
 * and an optional independent external shader.
 * RU: Проверить типизированные описания PBJ и точные биты метаданных на
 * сформированных записях и необязательном независимом внешнем шейдере.
 */

#include <stdio.h>
#include <string.h>
#include <math.h>
#include <limits.h>
#include "flashvm/pbj_info.h"


/* EN: Return nonzero on success, otherwise print specific label.
 * RU: Вернуть ненулевое значение при успехе, иначе вывести пояснение label.
 */
static int check(int condition, const char *label)
{
    if (!condition) {
        fprintf(stderr, "PBJ info: %s\n", label);
        return 0;
    }
    return 1;
}


/* EN: Append zero-terminated text to dst at pos; caller supplies capacity.
 * RU: Добавить строку с NUL в dst с pos; вызывающий обеспечивает ёмкость.
 */
static size_t string(unsigned char *dst, size_t pos, const char *text)
{
    size_t n;

    n = strlen(text) + 1;
    memcpy(dst + pos, text, n);
    return pos + n;
}


/* EN: Write raw binary32 word in big-endian order to dst at pos.
 * RU: Записать сырое слово binary32 в big-endian в dst с pos.
 */
static size_t word(unsigned char *dst, size_t pos, unsigned long bits)
{
    unsigned int shift;

    for (shift = 24; ; shift -= 8) {
        dst[pos++] = (unsigned char)(bits >> shift);
        if (shift == 0) {
            break;
        }
    }
    return pos;
}


/* EN: Independently derive number of fields from wire type for fixture writing.
 * RU: Независимо вычислить количество полей из wire type для построения теста.
 */
static size_t fields(unsigned int type)
{
    size_t side;

    if (type <= 4) {
        return type;
    }
    if (type <= 7) {
        side = type - 3;
        return side * side;
    }
    if (type <= 11) {
        return type - 7;
    }
    if (type == 12) {
        return 0;
    }
    return type - 12;
}


/* EN: Generate metadata of selected wire type; raw NaN bits are included
 * without C float aliasing. Return next byte position.
 * RU: Сформировать метаданные выбранного wire type; сырые биты NaN
 * без aliasing C float. Вернуть следующее смещение.
 */
static size_t metadata(unsigned char *dst, size_t pos, unsigned int type)
{
    size_t i;
    size_t count;
    unsigned int bits;

    dst[pos++] = FVM_PBJ_OP_META2;
    dst[pos++] = (unsigned char)type;
    pos = string(dst, pos, "value");
    count = fields(type);
    if (type <= 7) {
        for (i = 0; i < count; ++i) {
            pos = word(dst, pos, i == 0 ? 0x3f800000UL : 0x7fc01234UL);
        }
    } else if (type == 12) {
        dst[pos++] = 0xe9; /* EN: A raw non-ASCII byte; RU: сырой байт вне ASCII. */
        dst[pos++] = 0;
    } else {
        for (i = 0; i < count; ++i) {
            bits = i == 0 ? 0x8000U : 0x7fffU;
            dst[pos++] = (unsigned char)bits;
            dst[pos++] = (unsigned char)(bits >> 8);
        }
    }
    return pos;
}


/* EN: Append register declaration (q/type/reg/mask) and counted NUL name.
 * RU: Добавить объявление регистра (q/type/reg/mask) и имя с NUL.
 */
static size_t parameter(unsigned char *dst, size_t pos, unsigned int q,
                        unsigned int type, unsigned int reg, unsigned int mask)
{
    dst[pos++] = FVM_PBJ_OP_PARAMETER;
    dst[pos++] = (unsigned char)q;
    dst[pos++] = (unsigned char)type;
    dst[pos++] = (unsigned char)reg;
    dst[pos++] = (unsigned char)(reg >> 8);
    dst[pos++] = (unsigned char)mask;
    return string(dst, pos, "param");
}


/* EN: Compare decoded type, ownership, numeric cells or counted text against
 * source fixture. program remains live for borrowed metadata views.
 * RU: Сверить тип, владение, ячейки или строку с исходным тестом.
 * program жив до завершения использования заимствованных метаданных.
 */
static int compare_type(const FVM_Pbj *program, unsigned int type)
{
    FVM_PbjMetadataInfo info;
    size_t count;
    size_t i;
    int ok;

    count = fields(type);
    if (!check(fvm_pbj_metadata_info(program, type + 1, &info) == FVM_OK,
               "typed metadata query")) {
        return 0;
    }
    ok = check(info.record_index == type + 1 && info.owner_record == 1 &&
               info.type == (FVM_PbjType)type && info.key.size == 5 &&
               memcmp(info.key.bytes, "value", 5) == 0 && info.cell_count == count &&
               fvm_pbj_type_name(info.type) != NULL, "metadata descriptor");
    if (type <= 7) {
        for (i = 0; i < count; ++i) {
            ok = check(info.value.float_bits[i] ==
                       (i == 0 ? 0x3f800000UL : 0x7fc01234UL),
                       "preserve exact float bits") && ok;
        }
    } else if (type == 12) {
        ok = check(info.value.string.size == 1 && info.value.string.bytes[0] == 0xe9,
                   "no implicit transcoding") && ok;
    } else {
        for (i = 0; i < count; ++i) {
            ok = check(info.value.integers[i] == (i == 0 ? -32768L : 32767L),
                       "signed integer and raw bool") && ok;
        }
    }
    return ok;
}


/* EN: Construct every typed metadata shape, two register declarations and a
 * texture. Check owner association, raw name lifetime, and unchanged failures.
 * RU: Построить все типы метаданных, два объявления регистров и текстуру.
 * Проверить владельца, время жизни имени и неизменность выходов при ошибке.
 */
static int descriptors(void)
{
    unsigned char data[1024];
    FVM_Pbj *program;
    FVM_PbjParameterInfo param;
    FVM_PbjMetadataInfo meta;
    size_t pos;
    unsigned int type;
    int ok;

    pos = metadata(data, 0, 12);
    pos = parameter(data, pos, 1, 9, 0x8003U, 12);
    for (type = 1; type <= 16; ++type) {
        pos = metadata(data, pos, type);
    }
    pos = parameter(data, pos, 2, 6, 9, 3);
    data[pos++] = FVM_PBJ_OP_TEXTURE;
    data[pos++] = 7;
    data[pos++] = 3;
    pos = string(data, pos, "image");
    pos = metadata(data, pos, 8);

    program = NULL;
    if (!check(fvm_pbj_open(data, pos, &program, NULL) == FVM_OK, "open descriptors")) {
        return 0;
    }
    memset(data, 0, pos);
    ok = check(fvm_pbj_metadata_info(program, 0, &meta) == FVM_OK &&
               meta.owner_record == FVM_PBJ_NO_OWNER, "global owner");
    ok = check(fvm_pbj_parameter_info(program, 1, &param) == FVM_OK &&
               param.kind == FVM_PBJ_PARAMETER_INPUT && param.type == FVM_PBJ_TYPE_INT2 &&
               param.integer_bank == 1 && param.register_index == 3 && param.mask == 12 &&
               param.name_size == 5 && memcmp(param.name, "param", 5) == 0,
               "register descriptor and copied lifetime") && ok;
    for (type = 1; type <= 16; ++type) {
        ok = compare_type(program, type) && ok;
    }
    ok = check(fvm_pbj_parameter_info(program, 18, &param) == FVM_OK &&
               param.kind == FVM_PBJ_PARAMETER_OUTPUT &&
               param.type == FVM_PBJ_TYPE_MATRIX3X3 && param.register_index == 9 &&
               param.integer_bank == 0 && param.mask == 3, "matrix declaration") && ok;
    ok = check(fvm_pbj_parameter_info(program, 19, &param) == FVM_OK &&
               param.kind == FVM_PBJ_PARAMETER_TEXTURE &&
               param.type == FVM_PBJ_TYPE_NONE && param.texture_index == 7 &&
               param.texture_channels == 3 && param.register_index == 0,
               "texture descriptor") && ok;
    ok = check(fvm_pbj_metadata_info(program, 20, &meta) == FVM_OK &&
               meta.owner_record == 19, "texture metadata ownership") && ok;
    param.record_index = 987;
    meta.record_index = 654;
    ok = check(fvm_pbj_parameter_info(program, 0, &param) == FVM_NOT_FOUND &&
               param.record_index == 987 &&
               fvm_pbj_metadata_info(program, 1, &meta) == FVM_NOT_FOUND &&
               meta.record_index == 654, "nonmatching query unchanged") && ok;
    ok = check(fvm_pbj_metadata_info(program, 999, &meta) == FVM_NOT_FOUND &&
               meta.record_index == 654, "out-of-range query unchanged") && ok;
    ok = check(fvm_pbj_type_name(FVM_PBJ_TYPE_NONE) == NULL &&
               fvm_pbj_type_name((FVM_PbjType)255) == NULL, "unknown type name") && ok;
    fvm_pbj_close(program);
    return ok;
}


/* EN: Cover all wire qualifier bytes, last output in declaration order,
 * raw bytes, no-output and invalid-argument rollback.
 * RU: Все байты квалификатора, последний выход в порядке объявлений,
 * исходные байты, откат при отсутствии выхода и неверном аргументе.
 */
static int qualifiers(void)
{
    unsigned char bytes[16] = {
        FVM_PBJ_OP_PARAMETER, 0, 1, 7, 0, 8, 'a', 0,
        FVM_PBJ_OP_PARAMETER, 2, 1, 3, 0, 8, 'b', 0
    };
    FVM_PbjParameterInfo result;
    FVM_PbjRecord raw;
    FVM_Pbj *program;
    FVM_Result status;
    unsigned int q;
    int ok = 1;

    for (q = 0; q <= 255; ++q) {
        bytes[1] = (unsigned char)q;
        program = NULL;
        if (!check(fvm_pbj_open(bytes, 8, &program, NULL) == FVM_OK,
                   "all qualifier bytes admitted")) {
            return 0;
        }
        ok = check(fvm_pbj_record(program, 0, &raw) == FVM_OK &&
            raw.bytes[1] == q, "original qualifier byte") && ok;
        ok = check(fvm_pbj_parameter_info(program, 0, &result) == FVM_OK &&
            result.kind == (q == 2 ? FVM_PBJ_PARAMETER_OUTPUT : FVM_PBJ_PARAMETER_INPUT),
            "normalized qualifier") && ok;
        result.record_index = 123;
        status = fvm_pbj_last_output(program, &result);
        ok = check(q == 2 ? (status == FVM_OK && result.record_index == 0) :
            (status == FVM_NOT_FOUND && result.record_index == 123), "single declaration") && ok;
        fvm_pbj_close(program);
        program = NULL;
        if (!check(fvm_pbj_open(bytes, sizeof(bytes), &program, NULL) == FVM_OK,
                   "two declarations")) {
            return 0;
        }
        ok = check(fvm_pbj_last_output(program, &result) == FVM_OK &&
            result.record_index == 1 && result.register_index == 3 && result.name_size == 1 &&
            result.name[0] == 'b', "last output, not highest index") && ok;
        ok = check(fvm_pbj_last_output(program, NULL) == FVM_INVALID_ARGUMENT,
            "NULL output storage") && ok;
        fvm_pbj_close(program);
    }
    result.record_index = 123;
    return check(fvm_pbj_last_output(NULL, &result) == FVM_INVALID_ARGUMENT &&
        result.record_index == 123, "NULL program preserves output") && ok;
}


/* EN: Verify exact finite conversion and rejection without modifying output.
 * RU: Проверить точное конечное преобразование и отказ без изменения выхода.
 */
static int numbers(void)
{
    double value;
    int ok;

    value = 0.0;
    ok = check(fvm_pbj_binary32_number(0x3f800000UL, &value) == FVM_OK &&
               value == 1.0, "positive binary32");
    ok = check(fvm_pbj_binary32_number(0xc0000000UL, &value) == FVM_OK &&
               value == -2.0, "negative binary32") && ok;
    ok = check(fvm_pbj_binary32_number(1UL, &value) == FVM_OK &&
               value == ldexp(1.0, -149), "smallest subnormal binary32") && ok;
    ok = check(fvm_pbj_binary32_number(0x7f7fffffUL, &value) == FVM_OK &&
               value == ldexp(16777215.0, 104), "largest finite binary32") && ok;
    value = 123.0;
    ok = check(fvm_pbj_binary32_number(0x7f800000UL, &value) == FVM_UNSUPPORTED &&
               value == 123.0, "infinity rejected transactionally") && ok;
    ok = check(fvm_pbj_binary32_number(0x7fc12345UL, &value) == FVM_UNSUPPORTED &&
               value == 123.0, "NaN rejected transactionally") && ok;
#if ULONG_MAX > 0xffffffffUL
    ok = check(fvm_pbj_binary32_number(0x100000000UL, &value) == FVM_INVALID_ARGUMENT &&
               value == 123.0, "wider than binary32 rejected") && ok;
#endif
    return ok;
}


/* EN: Compare counted bytes to a known name, without requiring NUL.
 * RU: Сверить байты с длиной с известным именем, не требуя NUL.
 */
static int named(const unsigned char *bytes, size_t size, const char *name)
{
    return size == strlen(name) && memcmp(bytes, name, size) == 0;
}


/* EN: Inspect pinned independent shaderdata corpus; verify two textures,
 * parameter register masks and finite defaultValue/maxValue metadata.
 * RU: Просмотреть закреплённый внешний корпус shaderdata; проверить две
 * текстуры, маски параметров и конечные defaultValue/maxValue.
 */
static int external(const char *path)
{
    unsigned char data[4096];
    FVM_Pbj *program;
    FVM_PbjParameterInfo param;
    FVM_PbjMetadataInfo meta;
    FILE *file;
    size_t size;
    size_t i;
    size_t size_record;
    size_t radius_record;
    unsigned int textures;
    unsigned int found;
    double number;
    int ok;

    file = fopen(path, "rb");
    if (!check(file != NULL, "external file")) {
        return 0;
    }
    size = fread(data, 1, sizeof(data), file);
    ok = check(!ferror(file) && feof(file) && size < sizeof(data), "external extent");
    fclose(file);
    if (!ok) {
        return 0;
    }
    program = NULL;
    if (!check(fvm_pbj_open(data, size, &program, NULL) == FVM_OK,
               "external structural opening")) {
        return 0;
    }
    size_record = FVM_PBJ_NO_OWNER;
    radius_record = FVM_PBJ_NO_OWNER;
    textures = 0;
    found = 0;
    for (i = 0; i < fvm_pbj_record_count(program); ++i) {
        if (fvm_pbj_parameter_info(program, i, &param) == FVM_OK) {
            if (param.kind == FVM_PBJ_PARAMETER_TEXTURE) {
                ++textures;
                ok = check(param.texture_channels == 4, "external texture channels") && ok;
            } else if (named(param.name, param.name_size, "size")) {
                size_record = i;
                ok = check(param.type == FVM_PBJ_TYPE_FLOAT2 && param.mask == 3,
                           "external size type/mask") && ok;
            } else if (named(param.name, param.name_size, "radius")) {
                radius_record = i;
                ok = check(param.type == FVM_PBJ_TYPE_FLOAT && param.mask == 8,
                           "external radius type/mask") && ok;
            }
        } else if (fvm_pbj_metadata_info(program, i, &meta) == FVM_OK) {
            if (meta.owner_record == FVM_PBJ_NO_OWNER &&
                named(meta.key.bytes, meta.key.size, "version")) {
                ok = check(meta.type == FVM_PBJ_TYPE_INT && meta.value.integers[0] == 1,
                           "external global version") && ok;
                ++found;
            } else if (size_record != FVM_PBJ_NO_OWNER && meta.owner_record == size_record &&
                       named(meta.key.bytes, meta.key.size, "maxValue")) {
                ok = check(meta.type == FVM_PBJ_TYPE_FLOAT2 && meta.cell_count == 2 &&
                           fvm_pbj_binary32_number(meta.value.float_bits[1], &number) == FVM_OK &&
                           number == 100.5, "external vector metadata") && ok;
                ++found;
            } else if (radius_record != FVM_PBJ_NO_OWNER && meta.owner_record == radius_record &&
                       named(meta.key.bytes, meta.key.size, "defaultValue")) {
                ok = check(meta.type == FVM_PBJ_TYPE_FLOAT && meta.cell_count == 1 &&
                           fvm_pbj_binary32_number(meta.value.float_bits[0], &number) == FVM_OK &&
                           number == 25.0, "external default value") && ok;
                ++found;
            }
        }
    }
    ok = check(textures == 2 && found == 3 && size_record != FVM_PBJ_NO_OWNER &&
               radius_record != FVM_PBJ_NO_OWNER, "external descriptors covered") && ok;
    fvm_pbj_close(program);
    if (ok) {
        puts("External PBJ shaderdata metadata and parameter descriptors passed");
    }
    return ok;
}


/* EN: Run source-built probes and optional external fixture path.
 * RU: Запустить исходные проверки и необязательную внешнюю фикстуру.
 */
int main(int argc, char **argv)
{
    int ok;

    if (argc != 1 && argc != 2) {
        return 1;
    }
    ok = descriptors();
    ok = qualifiers() && ok;
    ok = numbers() && ok;
    if (argc == 2) {
        ok = external(argv[1]) && ok;
    }
    if (!ok) {
        return 1;
    }
    puts("PBJ typed metadata, 256 qualifiers, last output and binary32 conversion passed");
    return 0;
}
