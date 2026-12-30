/* Copyright (c) 2026 bhgv
 * EN: Bounded AGAL register intermediate form used by shared C code.
 * RU: Ограниченная форма AGAL с регистрами для общего C-кода.
 */
#ifndef FLASHVM_AGAL_PRIVATE_H
#define FLASHVM_AGAL_PRIVATE_H
#include "graphics_device_internal.h"

#define AGAL_MAGIC 0xa0U           /* Version marker / Маркер версии. */
#define AGAL_STAGE_MARKER 0xa1U    /* Shader stage marker / Маркер стадии. */
#define AGAL_VERSION 1UL           /* Legacy wire version / Версия формата. */
#define AGAL2_VERSION 2UL          /* Opt-in wire version / Явная версия формата. */
#define AGAL_INDIRECT_FLAG 128U    /* Indirect register bit / Бит косвенного регистра. */
#define AGAL_INDEX_LANE_COUNT 4U   /* Scalar index components / Компоненты индекса. */
#define AGAL_OFFSET_SIGN 128U      /* Sign threshold for wire displacement / Знак смещения. */
#define AGAL_OFFSET_MODULUS 256    /* Modulus of wire displacement / Модуль смещения. */
#define AGAL_MAX_INSTRUCTIONS 200U /* AGAL1 record cap / Предел AGAL1. */
#define AGAL2_MAX_INSTRUCTIONS 1024U /* AGAL2 record cap / Предел AGAL2. */
#define AGAL_HEADER_BYTES 7U       /* Version and stage / Версия и стадия. */
#define AGAL_RECORD_BYTES 24U      /* Instruction width / Ширина команды. */
#define AGAL1_TEMPS 8U             /* Legacy temporary registers / Временные AGAL1. */
#define AGAL_TEMPS 26U             /* Largest temporary bank / Максимум временных. */
#define AGAL_PLAN_TEMPS(plan) ((plan)->version == AGAL2_VERSION ? AGAL_TEMPS : AGAL1_TEMPS)
#define AGAL_PLAN_VERTEX_CONSTANTS(plan) ((plan)->version == AGAL2_VERSION ? \
    FVM_GRAPHICS_AGAL2_VERTEX_CONSTANTS : FVM_GRAPHICS_AGAL_CONSTANTS)
#define AGAL_PLAN_FRAGMENT_CONSTANTS(plan) ((plan)->version == AGAL2_VERSION ? \
    FVM_GRAPHICS_AGAL2_FRAGMENT_CONSTANTS : FVM_GRAPHICS_AGAL_FRAGMENT_CONSTANTS)
#define AGAL_PLAN_VARYINGS(plan) ((plan)->version == AGAL2_VERSION ? \
    FVM_GRAPHICS_AGAL2_VARYINGS : FVM_GRAPHICS_AGAL_VARYINGS)
#define AGAL_PLAN_SAMPLERS(plan) ((plan)->version == AGAL2_VERSION ? \
    FVM_GRAPHICS_AGAL2_TEXTURE_SLOTS : FVM_GRAPHICS_TEXTURE_SLOTS)
#define AGAL_XY 3U                 /* Two texture coordinates / Две координаты. */
#define AGAL_SAMPLER_TYPE 5U        /* Wire register type / Тип fs. */
#define AGAL_IGNORE_SAMPLER 4U      /* Special sampler nibble bit / Бит особого ниббла fs. */
#define AGAL_NIBBLE 15U             /* Four-bit sampler field / Ниббл. */
#define AGAL_BIAS_SCALE 8.0         /* Eight wire units per LOD / Единиц на LOD. */
#define AGAL_XYZ 7U                /* Three spatial lanes / Три компоненты. */
#define AGAL_DEPTH_WRITTEN 65536UL     /* Definite depth output / Запись глубины. */
#define AGAL_ALL 15U               /* Four lanes / Четыре компоненты. */

typedef enum AgalRegister
{
    AGAL_ATTRIBUTE = 0, /* va / Атрибут. */
    AGAL_CONSTANT = 1,  /* vc/fc / Константа. */
    AGAL_TEMP = 2,      /* vt/ft / Временный. */
    AGAL_OUTPUT = 3,    /* op/oc / Выход. */
    AGAL_VARYING = 4,   /* v / Межстадийный. */
    AGAL_DEPTH = 6      /* od / Глубина фрагмента. */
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
    AGAL_DDX = 26, /* Screen x derivative / Производная x. */
    AGAL_DDY = 27, /* Screen y derivative / Производная y. */
    AGAL_IFE = 28, /* Scalar equal / Равны. */
    AGAL_INE = 29, /* Scalar not equal / Не равны. */
    AGAL_IFG = 30, /* Scalar greater or equal / Не меньше. */
    AGAL_IFL = 31, /* Scalar less / Меньше. */
    AGAL_ELS = 32, /* Else / Иначе. */
    AGAL_EIF = 33, /* End if / Конец условия. */
    AGAL_KIL = 39, /* Discard / Отбросить. */
    AGAL_TEX = 40, /* Sample RGBA8 / Выборка RGBA8. */
    AGAL_SGE = 41, /* Greater or equal / Не меньше. */
    AGAL_SLT = 42, /* Less / Меньше. */
    AGAL_SGN = 43, /* Sign / Знак. */
    AGAL_SEQ = 44, /* Equal / Равны. */
    AGAL_SNE = 45  /* Not equal / Не равны. */
} AgalOpcode;


/* EN: Checked direct or relative source with original component selection.
 * RU: Проверенный прямой/косвенный источник с исходным выбором компонент. */
typedef struct AgalSource
{
    unsigned char reg;     /* Index in the admitted bank / Номер. */
    unsigned char type;    /* AgalRegister / Тип регистра. */
    unsigned char swizzle; /* Four packed two-bit selectors / Четыре селектора. */
    unsigned char indirect; /* Nonzero for vc indexed read / Косвенное чтение vc. */
    unsigned char index_type; /* va or vt bank / Банк va или vt. */
    unsigned char index_lane; /* Scalar component of index / Компонента индекса. */
    short offset; /* Signed wire displacement / Знаковое смещение. */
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
    AgalSource b;         /* Second source or fs index / Второй источник либо fs. */
    unsigned short target; /* Forward branch target / Цель перехода. */
    short bias;           /* Signed sampler LOD eighths / Знаковый LOD, восьмые. */
} AgalInstruction;


/* EN: One statically selected fs state; zero faces means unused.
 * RU: Одно статическое состояние fs; ноль граней — не используется. */
typedef struct AgalSampler
{
    unsigned char encoding; /* RGBA/DXT1/DXT5 / Кодировка. */
    unsigned char faces;   /* 1 or 6 / 1 или 6. */
    unsigned char ignore;  /* Preserve context state on bind / Сохранить состояние при bind. */
    unsigned char address; /* AGAL wrap nibble 0..3 / Ниббл wrap. */
    unsigned char filter;  /* Nearest or linear / Фильтр. */
    unsigned char mip;     /* None, nearest or linear / Mip. */
} AgalSampler;


/* EN: Owner-local, immutable-after-decode plan.
 * RU: Локальный план, неизменный после декодирования. */
typedef struct AgalPlan
{
    unsigned int version;  /* Exact admitted wire version / Версия формата. */
    unsigned int count;    /* Accepted instruction count / Число команд. */
    unsigned int stage;    /* 0 vertex or 1 fragment / Стадия. */
    unsigned int attributes; /* Used va slot mask / Маска используемых va. */
    unsigned int relative_constants; /* Full vertex bank needed / Нужен весь банк vc. */
    unsigned int derivatives; /* Needs a raster quad / Нужен квадрат проб. */
    unsigned int color_mask; /* Any output color registers / Выходные регистры цвета. */
    unsigned int writes_depth; /* Fragment od is present / Есть выход od. */
    unsigned int flow; /* Structured flow present / Есть ветвление. */
    unsigned int unsafe_flow_mips; /* fs inside branch or after KIL / fs в ветви или после KIL. */
    unsigned char may_write[FVM_GRAPHICS_AGAL2_VARYINGS]; /* Any vertex write / Любая запись. */
    unsigned char reads[FVM_GRAPHICS_AGAL2_VARYINGS];  /* Fragment read lanes / Чтение. */
    unsigned char writes[FVM_GRAPHICS_AGAL2_VARYINGS]; /* Definitely written vertex lanes / Гарантированная запись. */
    AgalSampler samplers[FVM_GRAPHICS_AGAL2_TEXTURE_SLOTS]; /* Static fs state / Состояние fs. */
    AgalInstruction *code; /* Owner-supplied exact record storage / Массив владельца. */
} AgalPlan;


/* EN: Check decoded plan against conservative constrained logical budgets;
 * no allocation or mutation. UNSUPPORTED if exceeded. Owner thread.
 * RU: Проверить логические лимиты ограниченного профиля декодированного
 * плана без выделения и изменений. UNSUPPORTED при превышении. */
FVM_Result fvm_agal_constrained_plan(const AgalPlan *plan);


/* EN: Validate header and exact record count before allocating code.
 * RU: Проверить заголовок и точное число команд до выделения массива. */
FVM_Result fvm_agal_record_count(const void *data, size_t bytes, unsigned int stage,
    unsigned int flags, unsigned int *out);


/* EN: Decode an exact stage byte span into owner-provided code storage,
 * validating all fields,
 * definite initialization and full output. Caller discards plan on error.
 * RU: Декодировать точный диапазон стадии в рабочий план, проверяя поля,
 * инициализацию и полный выход. При ошибке вызывающий отбрасывает план. */
FVM_Result fvm_agal_decode(const void *data, size_t bytes, unsigned int stage, unsigned int flags,
    AgalInstruction *code, unsigned int capacity, AgalPlan *plan);


/* EN: Convert admitted wire state to the common independent-axis sampler.
 * RU: Преобразовать допущенное состояние в независимые оси общего семплера. */
void fvm_agal_sampler_state(const AgalSampler *sampler, FVM_GraphicsSamplerState *out);


/* EN: Apply static sampler fields on a successful program bind/upload.
 * RU: Применить статические поля семплера при успешном bind/upload. */
void fvm_agal_apply_sampler_bank(FVM_GraphicsDevice *device, const AgalPlan *plan);


/* EN: Resolve the effective state for an admitted slot, without callbacks.
 * RU: Разрешить эффективное состояние допущенного слота без callback. */
void fvm_agal_effective_sampler_state(FVM_GraphicsDevice *device, const AgalPlan *plan,
    unsigned int slot, int bound, FVM_GraphicsSamplerState *out);


/* EN: Return source lane mask in swizzled order and source count for opcode.
 * RU: Вернуть маску компонент после swizzle и число источников команды. */
unsigned int fvm_agal_read_mask(unsigned int opcode, unsigned int mask);


/* EN: Return one or two sources for supported opcode, zero otherwise.
 * RU: Вернуть один или два источника поддержанной команды, иначе ноль. */
unsigned int fvm_agal_arity(unsigned int opcode);


/* EN: Borrow one set of stage input banks. Caller proves adequate array
 * length; legacy invocation is forbidden for a plan using v8/v9.
 * RU: Заимствовать набор входных банков. Вызывающий проверяет размеры;
 * старый вызов запрещён для плана с v8/v9. */
typedef struct AgalInvocation
{
    const float (*attributes)[4]; /* va, vertex only / Только вершина. */
    const float (*constants)[4]; /* Stage constant storage / Банк стадии. */
    const float (*varyings)[4]; /* v, fragment only / Только фрагмент. */
} AgalInvocation;


/* EN: Execute a complete aligned fragment quad, ordered bottom-left,
 * bottom-right, top-left, top-right. Publish only the selected real lane.
 * depth_out, when supplied, gets raw od.x or zero if absent/discarded.
 * A plan writing od requires it. Both outputs stay unchanged on failure.
 * RU: Исполнить выровненный квадрат фрагментов: нижний левый, нижний
 * правый, верхний левый, верхний правый. Публикуется выбранная проба.
 * depth_out получает od.x или ноль при отсутствии/отбрасывании; для od
 * обязателен. При ошибке оба выхода неизменны. */
FVM_Result fvm_agal_evaluate_quad(FVM_GraphicsDevice *device, const AgalPlan *plan,
    const AgalInvocation *inputs, unsigned int center, FVM_GraphicsShaderOutputs2 *out, float *depth_out, float (*extra_out)[4]);


/* EN: Execute center and optional helper fragments in instruction order.
 * Valid bits select initialized views with bank_count available rows each.
 * Publish full center result only on success; helpers never publish.
 * depth_out follows the same contract as evaluate_quad.
 * RU: Исполнить центр и соседей синхронно; биты valid выбирают заполненные
 * представления, bank_count — доступные строки констант. Публикуется только
 * полный результат центра и только при успехе. depth_out — как в evaluate_quad. */
FVM_Result fvm_agal_evaluate_samples(FVM_GraphicsDevice *device, const AgalPlan *plan,
    const AgalInvocation *inputs, unsigned int bank_count, unsigned int valid,
    int bound, FVM_GraphicsShaderOutputs2 *out, float *depth_out, float (*extra_out)[4]);


/* EN: Verify all referenced fs tokens and dimensions before invocation/draw.
 * RU: Проверить все используемые токены fs и размерность до вызова/рисования. */
FVM_Result fvm_agal_sampler_preflight(FVM_GraphicsDevice *device, const AgalPlan *plan,
    int bound, FVM_GraphicsSamplerState *states);


/* EN: Read normalized texel using decoded state and signed LOD bias.
 * RU: Прочитать нормированный тексель по декодированному состоянию и LOD bias. */
FVM_Result fvm_agal_sample(FVM_GraphicsDevice *device, const AgalSampler *sampler,
    const FVM_GraphicsSamplerState *state, unsigned int slot, short bias, double lod, const double *coordinates, float *out);


/* EN: Compute implicit LOD from actual swizzled tex coordinates before
 * address normalization; valid contains center plus available neighbors.
 * RU: Вычислить LOD по координатам tex после swizzle, до нормализации;
 * valid содержит центр и доступных соседей. */
FVM_Result fvm_agal_lod(FVM_GraphicsDevice *device, const AgalSampler *sampler,
    const FVM_GraphicsSamplerState *state, unsigned int slot, double coordinates[FVM_FRAGMENT_SAMPLES][4],
    unsigned int valid, double *out);


/* EN: Emit already validated plan, or count if text is null; includes NUL.
 * Caller guarantees sufficient capacity on actual emission.
 * RU: Выдать проверенный план или посчитать при text=null, включая NUL.
 * При выдаче вызывающий обеспечивает достаточный размер. */
size_t fvm_agal_glsl(const AgalPlan *plan, FVM_GraphicsShaderDialect dialect, char *text);


/* EN: Count or write a checked stage in ESSL3 for the internal GL device.
 * Returns bytes including NUL. Pass NULL first, then an exact-size buffer.
 * RU: Посчитать или написать проверенную стадию на ESSL3 для устройства GL.
 * Возвращает размер с NUL. Передать NULL, затем буфер точного размера. */
size_t fvm_agal_essl3(const AgalPlan *plan, char *text);

#endif
