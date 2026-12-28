/* Copyright (c) 2026 bhgv
 * EN: Bounded AGAL1 direct-register intermediate form used by shared C code.
 * RU: Ограниченная форма AGAL1 с прямыми регистрами для общего C-кода.
 */
#ifndef FLASHVM_AGAL_PRIVATE_H
#define FLASHVM_AGAL_PRIVATE_H
#include "flashvm/graphics_program.h"

#define AGAL_MAGIC 0xa0U           /* Version marker / Маркер версии. */
#define AGAL_STAGE_MARKER 0xa1U    /* Shader stage marker / Маркер стадии. */
#define AGAL_VERSION 1UL           /* Accepted wire version / Версия формата. */
#define AGAL_INDIRECT_FLAG 128U    /* Indirect register bit / Бит косвенного регистра. */
#define AGAL_MAX_INSTRUCTIONS 200U /* AGAL1 straight-line cap / Предел AGAL1. */
#define AGAL_HEADER_BYTES 7U       /* Version and stage / Версия и стадия. */
#define AGAL_RECORD_BYTES 24U      /* Instruction width / Ширина команды. */
#define AGAL_TEMPS 8U              /* Temporary registers / Временные. */
#define AGAL_FRAGMENT_CONSTANTS FVM_GRAPHICS_AGAL_FRAGMENT_CONSTANTS
#define AGAL_XYZ 7U                /* Three spatial lanes / Три компоненты. */
#define AGAL_ALL 15U               /* Four lanes / Четыре компоненты. */

typedef enum AgalRegister
{
    AGAL_ATTRIBUTE = 0, /* va / Атрибут. */
    AGAL_CONSTANT = 1,  /* vc/fc / Константа. */
    AGAL_TEMP = 2,      /* vt/ft / Временный. */
    AGAL_OUTPUT = 3,    /* op/oc / Выход. */
    AGAL_VARYING = 4,   /* v / Межстадийный. */
    AGAL_SAMPLER = 5    /* fs / Сэмплер. */
} AgalRegister;


/* EN: Exact AGAL1 opcode assignments; unsupported operations are not admitted.
 * RU: Точные коды AGAL1; неподдержанные команды не допускаются. */
typedef enum AgalOpcode
{
    AGAL_MOV = 0,  /* Copy / Копия. */
    AGAL_ADD = 1,  /* Sum / Сумма. */
    AGAL_SUB = 2,  /* Difference / Разность. */
    AGAL_MUL = 3,  /* Product / Произведение. */
    AGAL_DIV = 4,  /* Quotient / Частное. */
    AGAL_RCP = 5,  /* Reciprocal / Обратное. */
    AGAL_MIN = 6,  /* Minimum / Минимум. */
    AGAL_MAX = 7,  /* Maximum / Максимум. */
    AGAL_FRC = 8,  /* Fraction / Дробь. */
    AGAL_SQT = 9,  /* Square root / Корень. */
    AGAL_RSQ = 10, /* Reciprocal root / Обратный корень. */
    AGAL_POW = 11, /* Power / Степень. */
    AGAL_LOG = 12, /* Base-two logarithm / Логарифм 2. */
    AGAL_EXP = 13, /* Base-two exponent / Экспонента 2. */
    AGAL_NRM = 14, /* Normalize xyz / Нормализация xyz. */
    AGAL_SIN = 15, /* Sine / Синус. */
    AGAL_COS = 16, /* Cosine / Косинус. */
    AGAL_CRS = 17, /* Cross product / Векторное произведение. */
    AGAL_DP3 = 18, /* Dot xyz / Скалярное xyz. */
    AGAL_DP4 = 19, /* Dot xyzw / Скалярное xyzw. */
    AGAL_ABS = 20, /* Absolute / Модуль. */
    AGAL_NEG = 21, /* Negate / Смена знака. */
    AGAL_SAT = 22, /* Clamp / Ограничить. */
    AGAL_M33 = 23, /* Matrix 3x3 / Матрица 3x3. */
    AGAL_M44 = 24, /* Matrix 4x4 / Матрица 4x4. */
    AGAL_M34 = 25, /* Matrix 3x4 / Матрица 3x4. */
    AGAL_KIL = 39, /* Discard / Отбросить. */
    AGAL_TEX = 40, /* Base-level sampling / Выборка базового уровня. */
    AGAL_SGE = 41, /* Greater or equal / Не меньше. */
    AGAL_SLT = 42, /* Less / Меньше. */
    AGAL_SGN = 43, /* Sign / Знак. */
    AGAL_SEQ = 44, /* Equal / Равны. */
    AGAL_SNE = 45  /* Not equal / Не равны. */
} AgalOpcode;


/* EN: Checked direct source with original component selection.
 * RU: Проверенный прямой источник с исходным выбором компонент. */
typedef struct AgalSource
{
    unsigned char reg;     /* Index in the admitted bank / Номер. */
    unsigned char type;    /* AgalRegister / Тип регистра. */
    unsigned char swizzle; /* Four packed two-bit selectors / Четыре селектора. */
} AgalSource;


/* EN: One decoded operation; unused fields are zero.
 * RU: Одна декодированная операция; неиспользуемые поля нулевые. */
typedef struct AgalInstruction
{
    unsigned char opcode; /* AgalOpcode / Код. */
    unsigned char reg;    /* Destination index / Номер назначения. */
    unsigned char type;   /* Destination bank / Тип назначения. */
    unsigned char mask;   /* Destination lane mask / Маска. */
    AgalSource a;         /* First source / Первый источник. */
    AgalSource b;         /* Second source or fs index / Второй источник или fs. */
    unsigned char sampler_dimension; /* 0 2D, 1 cube / Размерность. */
    unsigned char sampler_wrap;   /* 0 clamp, 1 repeat / Адресация. */
    unsigned char sampler_filter; /* 0 nearest, 1 linear / Фильтр. */
} AgalInstruction;


/* EN: Fixed owner-local, immutable-after-decode plan.
 * RU: Фиксированный локальный план, неизменный после декодирования. */
typedef struct AgalPlan
{
    unsigned int count;    /* Accepted instruction count / Число команд. */
    unsigned int stage;    /* 0 vertex or 1 fragment / Стадия. */
    unsigned int samplers; /* Used fs slot mask / Маска fs. */
    unsigned int attributes; /* Used va slot mask / Маска используемых va. */
    unsigned char reads[FVM_GRAPHICS_AGAL_VARYINGS];  /* Fragment read lanes / Чтение. */
    unsigned char writes[FVM_GRAPHICS_AGAL_VARYINGS]; /* Vertex written lanes / Запись. */
    AgalInstruction code[AGAL_MAX_INSTRUCTIONS];      /* Decoded operations / Команды. */
} AgalPlan;


/* EN: Decode an exact stage byte span into a scratch plan, validating all fields,
 * definite initialization and full output. Caller discards plan on error.
 * RU: Декодировать точный диапазон стадии в рабочий план, проверяя поля,
 * инициализацию и полный выход. При ошибке вызывающий отбрасывает план. */
FVM_Result fvm_agal_decode(const void *data, size_t bytes, unsigned int stage, AgalPlan *plan);


/* EN: Return source lane mask in swizzled order and source count for opcode.
 * RU: Вернуть маску компонент после swizzle и число источников команды. */
unsigned int fvm_agal_read_mask(unsigned int opcode, unsigned int mask);


/* EN: Return one or two sources for supported opcode, zero otherwise.
 * RU: Вернуть один или два источника поддержанной команды, иначе ноль. */
unsigned int fvm_agal_arity(unsigned int opcode);


/* EN: Evaluate one validated plan; no output publication on error.
 * RU: Вычислить один проверенный план; при ошибке результат не публикуется. */
FVM_Result fvm_agal_evaluate(FVM_GraphicsDevice *device, const AgalPlan *plan, const FVM_GraphicsShaderInputs *inputs,
    FVM_GraphicsShaderOutputs *out);


/* EN: Emit already validated plan, or count if text is null; includes NUL.
 * Caller guarantees sufficient capacity on actual emission.
 * RU: Выдать проверенный план или посчитать при text=null, включая NUL.
 * При выдаче вызывающий обеспечивает достаточный размер. */
size_t fvm_agal_glsl(const AgalPlan *plan, FVM_GraphicsShaderDialect dialect, char *text);

#endif
