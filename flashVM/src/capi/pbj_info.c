/* Copyright (c) 2026 bhgv
 * EN: Decode typed PBJ declarations and metadata without a second parser.
 * RU: Декодировать типизированные объявления/метаданные PBJ без второго парсера.
 */

#include <string.h>
#include "flashvm/pbj_info.h"

#define PBJI_REGISTER_INDEX 0x7fffU   /* EN: Register address bits; RU: биты адреса регистра. */
#define PBJI_REGISTER_BANK 0x8000U    /* EN: Integer-bank bit; RU: бит целого банка. */
#define PBJI_INT_SIGN 0x8000U         /* EN: Sign of 16-bit cell; RU: знак ячейки 16 бит. */
#define PBJI_INT_MODULUS 65536L       /* EN: Sign-extension modulus; RU: модуль расширения знака. */
#define PBJI_FLOAT_BYTES 4            /* EN: Byte width of float; RU: длина float в байтах. */
#define PBJI_INT_BYTES 2              /* EN: Byte width of integer; RU: длина int в байтах. */


/* EN: Read LE16 at bytes with no alignment requirement.
 * RU: Прочитать LE16 из bytes без требования выравнивания.
 */
static unsigned int pbji_le16(const unsigned char *bytes)
{
    return (unsigned int)bytes[0] | ((unsigned int)bytes[1] << 8);
}


/* EN: Read exact BE32 bits at bytes with no host-endian reinterpretation.
 * RU: Прочитать точные биты BE32 без переинтерпретации порядка байтов хоста.
 */
static unsigned long pbji_be32(const unsigned char *bytes)
{
    return ((unsigned long)bytes[0] << 24) | ((unsigned long)bytes[1] << 16) |
           ((unsigned long)bytes[2] << 8) | (unsigned long)bytes[3];
}


/* EN: Number of numeric cells for type; zero for unknown/string/NONE.
 * RU: Число числовых ячеек type; ноль при неизвестном/строке/NONE.
 */
static size_t pbji_cells(FVM_PbjType type)
{
    size_t side;

    if (type >= FVM_PBJ_TYPE_FLOAT && type <= FVM_PBJ_TYPE_FLOAT4) {
        return (size_t)(type - FVM_PBJ_TYPE_FLOAT + 1);
    }
    if (type >= FVM_PBJ_TYPE_MATRIX2X2 && type <= FVM_PBJ_TYPE_MATRIX4X4) {
        side = (size_t)(type - FVM_PBJ_TYPE_MATRIX2X2 + 2);
        return side * side;
    }
    if (type >= FVM_PBJ_TYPE_INT && type <= FVM_PBJ_TYPE_INT4) {
        return (size_t)(type - FVM_PBJ_TYPE_INT + 1);
    }
    if (type >= FVM_PBJ_TYPE_BOOL && type <= FVM_PBJ_TYPE_BOOL4) {
        return (size_t)(type - FVM_PBJ_TYPE_BOOL + 1);
    }
    return 0;
}


/* EN: Distinguish float/vector/matrix type from the signed raw integer types.
 * RU: Отличить float/вектор/матрицу от сырых знаковых целых типов.
 */
static int pbji_float(FVM_PbjType type)
{
    return type >= FVM_PBJ_TYPE_FLOAT && type <= FVM_PBJ_TYPE_MATRIX4X4;
}


/* EN: Decode declaration at record_index; view is published only on success.
 * RU: Декодировать объявление record_index; результат публикуется при успехе.
 */
FVM_Result fvm_pbj_parameter_info(const FVM_Pbj *program, size_t record_index,
                                  FVM_PbjParameterInfo *out)
{
    FVM_PbjRecord record;
    FVM_PbjParameterInfo info;
    FVM_Result result;
    unsigned int reg;

    if (out == NULL) {
        return FVM_INVALID_ARGUMENT;
    }
    result = fvm_pbj_record(program, record_index, &record);
    if (result != FVM_OK) {
        return result;
    }
    if (record.opcode != FVM_PBJ_OP_PARAMETER && record.opcode != FVM_PBJ_OP_TEXTURE) {
        return FVM_NOT_FOUND;
    }
    memset(&info, 0, sizeof(info));
    info.record_index = record_index;
    info.name = record.name;
    info.name_size = record.name_size;
    if (record.opcode == FVM_PBJ_OP_TEXTURE) {
        info.kind = FVM_PBJ_PARAMETER_TEXTURE;
        info.type = FVM_PBJ_TYPE_NONE;
        info.texture_index = record.bytes[1];
        info.texture_channels = record.bytes[2];
    } else {
        /* EN: Historical qualifier semantics are not an enum cast.
         * RU: Историческая семантика квалификатора — не приведение к enum. */
        info.kind = record.bytes[1] == FVM_PBJ_PARAMETER_OUTPUT ?
            FVM_PBJ_PARAMETER_OUTPUT : FVM_PBJ_PARAMETER_INPUT;
        info.type = (FVM_PbjType)record.bytes[2];
        reg = pbji_le16(record.bytes + 3);
        info.register_index = reg & PBJI_REGISTER_INDEX;
        info.integer_bank = (reg & PBJI_REGISTER_BANK) != 0;
        info.mask = record.bytes[5];
    }
    *out = info;
    return FVM_OK;
}


/* EN: Select the last output declaration in live program, not the
 * highest register number. No allocation; borrowed out name follows
 * program lifetime. Leave out unchanged if no output or invalid argument.
 * RU: Выбрать последнее объявление выхода в живой program, а не
 * максимальный номер регистра. Без выделения; имя в out живёт как program.
 * При отсутствии выхода или неверном аргументе out неизменен.
 */
FVM_Result fvm_pbj_last_output(const FVM_Pbj *program, FVM_PbjParameterInfo *out)
{
    size_t i;
    FVM_PbjParameterInfo param;
    FVM_Result result;

    if (program == NULL || out == NULL) {
        return FVM_INVALID_ARGUMENT;
    }
    i = fvm_pbj_record_count(program);
    while (i != 0) {
        --i;
        result = fvm_pbj_parameter_info(program, i, &param);
        if (result == FVM_OK) {
            if (param.kind == FVM_PBJ_PARAMETER_OUTPUT) {
                *out = param;
                return FVM_OK;
            }
        } else if (result != FVM_NOT_FOUND) {
            return result;
        }
    }
    return FVM_NOT_FOUND;
}


/* EN: Decode typed metadata payload after its counted key.
 * RU: Декодировать типизированное значение метаданных после ключа с длиной.
 */
FVM_Result fvm_pbj_metadata_info(const FVM_Pbj *program, size_t record_index,
                                 FVM_PbjMetadataInfo *out)
{
    FVM_PbjRecord record;
    FVM_PbjMetadataInfo info;
    FVM_Result result;
    const unsigned char *payload;
    size_t length;
    size_t i;
    size_t start;
    unsigned int bits;

    if (out == NULL) {
        return FVM_INVALID_ARGUMENT;
    }
    result = fvm_pbj_record(program, record_index, &record);
    if (result != FVM_OK) {
        return result;
    }
    if (record.opcode != FVM_PBJ_OP_META1 && record.opcode != FVM_PBJ_OP_META2) {
        return FVM_NOT_FOUND;
    }

    memset(&info, 0, sizeof(info));
    info.record_index = record_index;
    info.owner_record = record.owner_record;
    info.key.bytes = record.name;
    info.key.size = record.name_size;
    info.type = (FVM_PbjType)record.bytes[1];

    /* EN: Opcode, type, key bytes and terminating NUL precede typed payload.
     * RU: Код, тип, байты ключа и завершающий NUL предшествуют значению. */
    start = record.name_size + 3;
    if (start > record.size) {
        return FVM_INVALID_ARGUMENT;
    }
    payload = record.bytes + start;
    length = record.size - start;
    info.cell_count = pbji_cells(info.type);

    if (info.type == FVM_PBJ_TYPE_STRING) {
        if (length == 0 || payload[length - 1] != 0) {
            return FVM_INVALID_ARGUMENT;
        }
        info.value.string.bytes = payload;
        info.value.string.size = length - 1;
    } else if (pbji_float(info.type)) {
        if (length != PBJI_FLOAT_BYTES * info.cell_count) {
            return FVM_INVALID_ARGUMENT;
        }
        for (i = 0; i < info.cell_count; ++i) {
            info.value.float_bits[i] = pbji_be32(payload + PBJI_FLOAT_BYTES * i);
        }
    } else if (info.cell_count != 0) {
        if (length != PBJI_INT_BYTES * info.cell_count) {
            return FVM_INVALID_ARGUMENT;
        }
        for (i = 0; i < info.cell_count; ++i) {
            bits = pbji_le16(payload + PBJI_INT_BYTES * i);
            info.value.integers[i] = bits & PBJI_INT_SIGN ?
                (long)bits - PBJI_INT_MODULUS : (long)bits;
        }
    } else {
        return FVM_UNSUPPORTED;
    }

    *out = info;
    return FVM_OK;
}


/* EN: Return stable public spelling for type without allocating.
 * RU: Вернуть постоянное публичное имя type без выделения памяти.
 */
const char *fvm_pbj_type_name(FVM_PbjType type)
{
    switch (type) {
    case FVM_PBJ_TYPE_FLOAT:
        return "float";
    case FVM_PBJ_TYPE_FLOAT2:
        return "float2";
    case FVM_PBJ_TYPE_FLOAT3:
        return "float3";
    case FVM_PBJ_TYPE_FLOAT4:
        return "float4";
    case FVM_PBJ_TYPE_MATRIX2X2:
        return "matrix2x2";
    case FVM_PBJ_TYPE_MATRIX3X3:
        return "matrix3x3";
    case FVM_PBJ_TYPE_MATRIX4X4:
        return "matrix4x4";
    case FVM_PBJ_TYPE_INT:
        return "int";
    case FVM_PBJ_TYPE_INT2:
        return "int2";
    case FVM_PBJ_TYPE_INT3:
        return "int3";
    case FVM_PBJ_TYPE_INT4:
        return "int4";
    case FVM_PBJ_TYPE_STRING:
        return "string";
    case FVM_PBJ_TYPE_BOOL:
        return "bool";
    case FVM_PBJ_TYPE_BOOL2:
        return "bool2";
    case FVM_PBJ_TYPE_BOOL3:
        return "bool3";
    case FVM_PBJ_TYPE_BOOL4:
        return "bool4";
    default:
        return NULL;
    }
}
