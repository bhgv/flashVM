/* Copyright (c) 2026 bhgv
 * EN: Typed, borrowed introspection of a structurally checked PBJ directory.
 * RU: Типизированный заимствованный просмотр структурно проверенного каталога PBJ.
 */

#ifndef FVM_PBJ_INFO_H
#define FVM_PBJ_INFO_H

#include "flashvm/pbj.h"

#ifdef __cplusplus
extern "C" {
#endif

#define FVM_PBJ_MAX_VALUE_CELLS 16    /* EN: Largest matrix value; RU: максимальная матрица. */
#define FVM_PBJ_MAX_INT_CELLS 4       /* EN: Largest int/bool vector; RU: максимальный int/bool-вектор. */


/* EN: Wire value type; NONE distinguishes texture descriptors from registers.
 * RU: Тип значения формата; NONE отличает текстурные описания от регистров.
 */
typedef enum FVM_PbjType {
    FVM_PBJ_TYPE_NONE = 0,       /* EN: Not a register or metadata value; RU: не регистр/метаданные. */
    FVM_PBJ_TYPE_FLOAT = 1,      /* EN: Float scalar; RU: скаляр float. */
    FVM_PBJ_TYPE_FLOAT2 = 2,     /* EN: Two float cells; RU: две ячейки float. */
    FVM_PBJ_TYPE_FLOAT3 = 3,     /* EN: Three float cells; RU: три ячейки float. */
    FVM_PBJ_TYPE_FLOAT4 = 4,     /* EN: Four float cells; RU: четыре ячейки float. */
    FVM_PBJ_TYPE_MATRIX2X2 = 5,  /* EN: Four wire float cells; RU: четыре ячейки float формата. */
    FVM_PBJ_TYPE_MATRIX3X3 = 6,  /* EN: Nine wire float cells; RU: девять ячеек float. */
    FVM_PBJ_TYPE_MATRIX4X4 = 7,  /* EN: Sixteen wire float cells; RU: шестнадцать ячеек float. */
    FVM_PBJ_TYPE_INT = 8,        /* EN: Signed 16-bit metadata cell; RU: знаковая 16-битная ячейка. */
    FVM_PBJ_TYPE_INT2 = 9,       /* EN: Two int cells; RU: две ячейки int. */
    FVM_PBJ_TYPE_INT3 = 10,      /* EN: Three int cells; RU: три ячейки int. */
    FVM_PBJ_TYPE_INT4 = 11,      /* EN: Four int cells; RU: четыре ячейки int. */
    FVM_PBJ_TYPE_STRING = 12,    /* EN: Counted raw metadata string; RU: сырая строка метаданных. */
    FVM_PBJ_TYPE_BOOL = 13,      /* EN: Raw signed 16-bit bool cell; RU: сырая знаковая ячейка bool. */
    FVM_PBJ_TYPE_BOOL2 = 14,     /* EN: Two bool cells; RU: две ячейки bool. */
    FVM_PBJ_TYPE_BOOL3 = 15,     /* EN: Three bool cells; RU: три ячейки bool. */
    FVM_PBJ_TYPE_BOOL4 = 16      /* EN: Four bool cells; RU: четыре ячейки bool. */
} FVM_PbjType;


/* EN: Distinguish input/output register declarations and input textures.
 * RU: Различать входные/выходные регистры и входные текстуры.
 */
typedef enum FVM_PbjParameterKind {
    FVM_PBJ_PARAMETER_INPUT = 1,   /* EN: Input register; RU: входной регистр. */
    FVM_PBJ_PARAMETER_OUTPUT = 2,  /* EN: Output register; RU: выходной регистр. */
    FVM_PBJ_PARAMETER_TEXTURE = 3  /* EN: Input texture; RU: входная текстура. */
} FVM_PbjParameterKind;


/* EN: Typed declaration with borrowed name, raw mask and wire register/index.
 * Texture descriptors have type NONE; register fields are zero for textures
 * and texture fields zero for registers. No claim of executable semantics.
 * RU: Типизированное объявление с заимствованным именем, маской, регистром/индексом.
 * У текстур type NONE; поля регистров нулевые у текстур, поля текстур нулевые
 * у регистров. Не заявляет исполняемую семантику.
 */
typedef struct FVM_PbjParameterInfo {
    size_t record_index;          /* EN: Position in directory, not AS index; RU: индекс каталога, не AS. */
    FVM_PbjParameterKind kind;    /* EN: Declaration category; RU: категория объявления. */
    FVM_PbjType type;             /* EN: Register type or NONE; RU: тип регистра или NONE. */
    const unsigned char *name;    /* EN: Borrowed raw name; RU: заимствованное сырое имя. */
    size_t name_size;             /* EN: Bytes, excluding NUL; RU: байты без NUL. */
    unsigned int register_index;  /* EN: Low 15 bits of wire register; RU: младшие 15 бит регистра. */
    unsigned int integer_bank;    /* EN: Raw bank bit as 0/1; RU: исходный бит банка как 0/1. */
    unsigned int mask;            /* EN: Vector mask or matrix side; RU: маска вектора/сторона матрицы. */
    unsigned int texture_index;   /* EN: Wire texture index; RU: индекс текстуры формата. */
    unsigned int texture_channels; /* EN: Declared texture channels; RU: объявленные каналы текстуры. */
} FVM_PbjParameterInfo;


/* EN: Metadata text is borrowed and counted, never implicitly transcoded.
 * RU: Текст метаданных заимствован, имеет длину и не перекодируется неявно.
 */
typedef struct FVM_PbjTextView {
    const unsigned char *bytes; /* EN: Borrowed bytes; RU: заимствованные байты. */
    size_t size;                /* EN: Length without NUL; RU: длина без NUL. */
} FVM_PbjTextView;


/* EN: Exact wire numeric payload or counted string. Inspect only the member
 * selected by type. Preserve float binary32 bits (including NaN/Inf) and
 * the signed raw bool value rather than guessing AS conversion.
 * RU: Точное числовое значение формата или строка с длиной. Читать только
 * член, указанный типом. Сохранять биты binary32 (включая NaN/Inf) и сырое
 * знаковое bool вместо угадывания преобразования AS.
 */
typedef union FVM_PbjValue {
    unsigned long float_bits[FVM_PBJ_MAX_VALUE_CELLS]; /* EN: Wire order; RU: порядок формата. */
    long integers[FVM_PBJ_MAX_INT_CELLS];              /* EN: Signed int/bool; RU: знаковый int/bool. */
    FVM_PbjTextView string;                            /* EN: Borrowed string; RU: заимствованная строка. */
} FVM_PbjValue;


/* EN: Typed metadata associated with directory owner or NO_OWNER. Both
 * counted key and any text value borrow storage until program close.
 * RU: Типизированные метаданные с владельцем каталога или NO_OWNER. Ключ и
 * текст значения заимствуют память до закрытия программы.
 */
typedef struct FVM_PbjMetadataInfo {
    size_t record_index;           /* EN: Source record; RU: исходная запись. */
    size_t owner_record;           /* EN: Parameter index or sentinel; RU: индекс параметра или маркер. */
    FVM_PbjType type;              /* EN: Active value type; RU: активный тип значения. */
    FVM_PbjTextView key;           /* EN: Borrowed key; RU: заимствованный ключ. */
    size_t cell_count;             /* EN: Numeric cells, zero for string; RU: число ячеек, ноль для строки. */
    FVM_PbjValue value;            /* EN: Decoded payload; RU: декодированное значение. */
} FVM_PbjMetadataInfo;


/* EN: Decode declaration by record_index of live program into out.
 * Required out unchanged on error. No allocation; borrowed name lifetime
 * matches program. Non-declaration/absent index returns NOT_FOUND.
 * RU: Декодировать объявление record_index живой программы в out.
 * Обязательный out не меняется при ошибке. Без выделения; имя живёт как program.
 * Не объявление/нет индекса — NOT_FOUND.
 */
FVM_API FVM_Result fvm_pbj_parameter_info(const FVM_Pbj *program,
                                         size_t record_index,
                                         FVM_PbjParameterInfo *out);


/* EN: Select the last output declaration of live program in wire order.
 * Required out receives a borrowed descriptor; name follows program lifetime.
 * NOT_FOUND when no output; INVALID_ARGUMENT on NULL. No allocation or
 * mutation; out unchanged on failure. Does not check executable validity.
 * RU: Найти последнее объявление выхода живой program в порядке формата.
 * Обязательный out получает заимствованное описание; имя живёт как program.
 * NOT_FOUND при отсутствии выхода; INVALID_ARGUMENT при NULL. Без выделения
 * и изменения программы; out неизменен при отказе. Не проверяет исполнимость.
 */
FVM_API FVM_Result fvm_pbj_last_output(const FVM_Pbj *program,
                                      FVM_PbjParameterInfo *out);


/* EN: Decode metadata record_index of live program into required out; output
 * unchanged on errors. Key/string views borrow program; numeric payload copied.
 * RU: Декодировать метаданные record_index живой program в обязательный out;
 * при ошибке неизменен. Ключ/строка заимствованы; числа скопированы.
 */
FVM_API FVM_Result fvm_pbj_metadata_info(const FVM_Pbj *program,
                                        size_t record_index,
                                        FVM_PbjMetadataInfo *out);


/* EN: Borrow static AS-style type spelling, or NULL for NONE/unknown.
 * RU: Заимствовать постоянное имя типа в стиле AS или NULL для NONE/неизвестного.
 */
FVM_API const char *fvm_pbj_type_name(FVM_PbjType type);


/* EN: Convert exact finite binary32 bits to double without host byte-order
 * dependence. Nonfinite/unsupported host returns UNSUPPORTED; bits wider than
 * 32 or NULL out invalid. On any failure out unchanged.
 * RU: Преобразовать точные конечные биты binary32 в double без зависимости
 * от порядка байтов хоста. Неконечное/неподдержанный хост — UNSUPPORTED;
 * более 32 бит или NULL out недопустимы. При ошибке out неизменен.
 */
FVM_API FVM_Result fvm_pbj_binary32_number(unsigned long bits, double *out);

#ifdef __cplusplus
}
#endif

#endif
