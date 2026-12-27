/* Copyright (c) 2026 bhgv
 * EN: Private finite-float plan representation and wire semantic helpers.
 * RU: Внутреннее представление плана конечных float и помощники семантики формата.
 */

#ifndef FVM_PBJ_FLOAT_PRIVATE_H
#define FVM_PBJ_FLOAT_PRIVATE_H

#include "flashvm/pbj_number_plan.h"

#define PBJF_OP_SUB 0x02       /* EN: Subtract; RU: вычитание. */
#define PBJF_OP_MUL 0x03       /* EN: Multiply; RU: умножение. */
#define PBJF_OP_RCP 0x04       /* EN: Reciprocal; RU: обратное. */
#define PBJF_OP_DIV 0x05       /* EN: Divide; RU: деление. */
#define PBJF_OP_ATAN2 0x06     /* EN: Two-argument arctangent; RU: арктангенс двух аргументов. */
#define PBJF_OP_POW 0x07       /* EN: Power; RU: степень. */
#define PBJF_OP_MOD 0x08       /* EN: Remainder; RU: остаток. */
#define PBJF_OP_MIN 0x09       /* EN: Minimum; RU: минимум. */
#define PBJF_OP_MAX 0x0a       /* EN: Maximum; RU: максимум. */
#define PBJF_OP_STEP 0x0b      /* EN: Step; RU: ступень. */
#define PBJF_OP_SIN 0x0c       /* EN: Sine; RU: синус. */
#define PBJF_OP_COS 0x0d       /* EN: Cosine; RU: косинус. */
#define PBJF_OP_TAN 0x0e       /* EN: Tangent; RU: тангенс. */
#define PBJF_OP_ASIN 0x0f      /* EN: Arcsine; RU: арксинус. */
#define PBJF_OP_ACOS 0x10      /* EN: Arccosine; RU: арккосинус. */
#define PBJF_OP_ATAN 0x11      /* EN: Arctangent; RU: арктангенс. */
#define PBJF_OP_EXP 0x12       /* EN: Natural exponential; RU: экспонента. */
#define PBJF_OP_EXP2 0x13      /* EN: Base-two exponential; RU: степень двойки. */
#define PBJF_OP_LOG 0x14       /* EN: Natural logarithm; RU: натуральный логарифм. */
#define PBJF_OP_LOG2 0x15      /* EN: Base-two logarithm; RU: двоичный логарифм. */
#define PBJF_OP_SQRT 0x16      /* EN: Square root; RU: квадратный корень. */
#define PBJF_OP_RSQRT 0x17     /* EN: Inverse square root; RU: обратный корень. */
#define PBJF_OP_ABS 0x18       /* EN: Absolute value; RU: модуль. */
#define PBJF_OP_SIGN 0x19      /* EN: Sign; RU: знак. */
#define PBJF_OP_FLOOR 0x1a     /* EN: Round down; RU: округление вниз. */
#define PBJF_OP_CEIL 0x1b      /* EN: Round up; RU: округление вверх. */
#define PBJF_OP_FRACT 0x1c     /* EN: Fraction from floor; RU: дробная часть от floor. */
#define PBJF_OP_MOV 0x1d       /* EN: Copy; RU: копирование. */
#define PBJF_OP_FLOAT_INT 0x1e /* EN: Convert float to signed int; RU: float в знаковый int. */
#define PBJF_OP_INT_FLOAT 0x1f /* EN: Convert signed int to float; RU: знаковый int в float. */
#define PBJF_OP_MATMAT 0x20    /* EN: Matrix times matrix; RU: произведение матриц. */
#define PBJF_OP_VECMAT 0x21    /* EN: Row vector times matrix; RU: вектор-строка на матрицу. */
#define PBJF_OP_MATVEC 0x22    /* EN: Matrix times column vector; RU: матрица на вектор-столбец. */
#define PBJF_MATRIX_CELLS 16   /* EN: Largest matrix; RU: наибольшая матрица. */
#define PBJF_OP_NORMALIZE 0x23 /* EN: Unit vector; RU: единичный вектор. */
#define PBJF_OP_LENGTH 0x24    /* EN: Vector length; RU: длина вектора. */
#define PBJF_OP_DISTANCE 0x25  /* EN: Euclidean distance; RU: евклидово расстояние. */
#define PBJF_OP_DOT 0x26       /* EN: Dot product; RU: скалярное произведение. */
#define PBJF_OP_CROSS 0x27     /* EN: Cross product; RU: векторное произведение. */
#define PBJF_OP_EQUAL 0x28     /* EN: Equal; RU: равно. */
#define PBJF_OP_NOT_EQUAL 0x29 /* EN: Not equal; RU: не равно. */
#define PBJF_OP_LESS 0x2a      /* EN: Less than; RU: меньше. */
#define PBJF_OP_LESS_EQUAL 0x2b /* EN: Less or equal; RU: меньше или равно. */
#define PBJF_OP_LOGICAL_NOT 0x2c /* EN: Historical bitwise complement; RU: историческое побитовое НЕ. */
#define PBJF_OP_LOGICAL_AND 0x2d /* EN: Integer logical AND; RU: целочисленное логическое И. */
#define PBJF_OP_LOGICAL_OR 0x2e /* EN: Integer logical OR; RU: целочисленное логическое ИЛИ. */
#define PBJF_OP_LOGICAL_XOR 0x2f /* EN: Canonical boolean XOR; RU: XOR канонических bool. */
#define PBJF_OP_BOOL_FLOAT 0x38 /* EN: Historical zero result; RU: исторический нулевой результат. */
#define PBJF_OP_INT_BOOL 0x39 /* EN: Historical int-preserving conversion; RU: историческое сохранение int. */
#define PBJF_OP_BOOL_INT 0x3a /* EN: Canonical bool to int; RU: канонический bool в int. */
#define PBJF_OP_BOOL_ANY 0x3d /* EN: Any canonical bool lane; RU: любой канонический bool. */
#define PBJF_OP_FLOAT_BOOL 0x37 /* EN: Finite nonzero test; RU: проверка конечного ненуля. */
#define PBJF_DST_INT 1          /* EN: Destination register in int bank; RU: назначение в int-банке. */
#define PBJF_SRC_INT 2          /* EN: Source register in int bank; RU: источник в int-банке. */
#define PBJF_TYPED_OP 4         /* EN: Typed executor required; RU: нужен типизированный исполнитель. */
#define PBJF_SRC_COUNT_MASK 3U         /* EN: Source lane count minus one; RU: число каналов минус один. */
#define PBJF_MATRIX_MASK 12U           /* EN: Matrix mode bits; RU: биты режима матрицы. */
#define PBJF_SWIZZLE_MASK 3U           /* EN: One swizzle lane; RU: один канал swizzle. */
#define PBJF_LANES 4           /* EN: Channels per register; RU: каналов на регистр. */
#define PBJF_MASK_R 8          /* EN: First channel bit; RU: бит первого канала. */
#define PBJF_MASK_ALL 15       /* EN: All channel bits; RU: все биты каналов. */
#define PBJF_INTEGER_BANK 0x8000U /* EN: Integer register tag; RU: признак целого регистра. */
#define PBJF_TEXTURES 256     /* EN: Wire texture-index space; RU: пространство индекса текстуры. */
#define PBJF_SIGNED32_MIN (-2147483648.0) /* EN: Minimum exact signed32 cell; RU: минимум signed32. */
#define PBJF_SIGNED32_MAX 2147483647.0    /* EN: Maximum exact signed32 cell; RU: максимум signed32. */


/* EN: Channel address within either validated register bank.
 * RU: Адрес канала в любом проверенном банке регистров.
 */
typedef struct PbjfCell {
    unsigned short reg;        /* EN: Register index; RU: индекс регистра. */
    unsigned char lane;        /* EN: Zero-based lane; RU: канал с нуля. */
} PbjfCell;


/* EN: Decoded bounded operation; packed lane lists preserve source swizzle
 * and destination mask ordering. All referenced registers are bounded.
 * RU: Декодированная ограниченная команда; списки каналов сохраняют swizzle
 * и порядок маски назначения. Все регистры ограничены.
 */
typedef struct PbjfOp {
    unsigned char opcode;       /* EN: Admitted opcode; RU: допустимый код. */
    unsigned char count;        /* EN: Written lane count; RU: число записанных каналов. */
    unsigned char src_count;    /* EN: Explicit normal-op read lanes; RU: каналы чтения обычной команды. */
    unsigned char bank_mode;    /* EN: Typed bank flags; RU: признаки типизированных банков. */
    unsigned char matrix_side;  /* EN: 0 or matrix side 2..4; RU: 0 или сторона матрицы 2..4. */
    unsigned char dead_padding; /* EN: Unread padding-derived result bits; RU: нечитаемые биты результата дополнения. */
    unsigned short dst;         /* EN: Destination register; RU: регистр назначения. */
    unsigned short branch_target; /* EN: Forward PC for IF/ELSE; RU: прямой PC для IF/ELSE. */
    PbjfCell condition;          /* EN: Initialized scalar int condition; RU: условие из int-скаляра. */
    PbjfCell alternative;        /* EN: SELECT false scalar; RU: скаляр SELECT при лжи. */
    unsigned short src;         /* EN: Source register; RU: регистр источника. */
    unsigned char dst_lane[PBJF_LANES]; /* EN: Ordered write lanes; RU: каналы записи по порядку. */
    unsigned char src_lane[PBJF_LANES]; /* EN: Source swizzle; RU: перестановка источника. */
    unsigned char texture;      /* EN: Wire texture index; RU: индекс текстуры. */
    unsigned char texture_channels; /* EN: Actual callback cell count; RU: число ячеек функции выборки. */
    long integer_immediate;      /* EN: Decoded signed32 LOAD; RU: декодированная знаковая LOAD32. */
    float immediate;            /* EN: LOAD value; RU: значение LOAD. */
} PbjfOp;


/* EN: Immutable executable plan with explicit bounded input/output addresses.
 * RU: Неизменяемый исполняемый план с явными ограниченными адресами входа/выхода.
 */
struct FVM_PbjFloatPlan {
    FVM_PbjFloatInfo info;          /* EN: Counts in cells/ops; RU: числа ячеек/команд. */
    PbjfCell inputs[FVM_PBJ_FLOAT_INPUTS]; /* EN: Flattened input map; RU: карта входов. */
    PbjfCell zero_inputs[FVM_PBJ_FLOAT_INPUTS * 3]; /* EN: Explicit RGBA input padding; RU: явное дополнение входа RGBA. */
    int zero_output;               /* EN: Selected output starts zero; RU: выбранный выход изначально нулевой. */
    size_t zero_input_count;       /* EN: Number of implicit zero cells; RU: число неявных нулевых ячеек. */
    unsigned char input_bank[FVM_PBJ_FLOAT_INPUTS]; /* EN: 0=float, 1=int; RU: банк входа. */
    int has_integer_inputs;        /* EN: Reject lossy legacy float input; RU: запрет float-входа. */
    PbjfCell outputs[PBJF_LANES];   /* EN: Output map; RU: карта выхода. */
    unsigned char textures[PBJF_TEXTURES]; /* EN: Channel count per index or zero; RU: каналы по индексу или ноль. */
    size_t texture_count;         /* EN: Declared textures; RU: объявленные текстуры. */
    PbjfOp *ops;                   /* EN: Owned decoded instructions; RU: собственные команды. */
};


/* EN: Return register-channel count and write ordered lanes for four-bit mask.
 * RU: Вернуть число каналов и записать их порядок для четырёхбитной маски.
 */
unsigned int pbjf_lanes(unsigned int mask, unsigned char *lanes);


/* EN: Validate a contiguous packed matrix register range and map a column-major cell.
 * RU: Проверить непрерывный диапазон регистров матрицы и отобразить ячейку по столбцам.
 */
int pbjf_matrix_range(unsigned int reg, unsigned int side);
PbjfCell pbjf_matrix_cell(unsigned int reg, unsigned int side, unsigned int index);


/* EN: Nonzero for finite representable float value (including signed zero).
 * RU: Ненулевое значение для конечного float (включая знаковый ноль).
 */
int pbjf_finite(float value);


/* EN: Nonzero when an opcode reads destination as first operand.
 * RU: Ненулевое значение, если код читает назначение как первый операнд.
 */
int pbjf_binary(unsigned int opcode);


/* EN: Decode a little-endian wire register word.
 * RU: Декодировать слово регистра little-endian. */
unsigned int pbjf_register(const unsigned char *bytes);


/* EN: Return nonzero for opcodes always decoded by the typed bank handler.
 * RU: Неноль для кодов, всегда разбираемых обработчиком типизированных банков. */
int pbjf_typed_opcode(unsigned int opcode);


/* EN: Check both bank masks and validate typed instruction operands.
 * RU: Проверить маски обоих банков и операнды типизированной команды. */
FVM_Result pbjf_decode_typed(const FVM_PbjRecord *record,
    unsigned char *initialized, unsigned char *int_initialized, PbjfOp *op);


/* EN: Execute one validated typed operation without partially writing lanes.
 * RU: Выполнить проверенную типизированную команду без частичной записи каналов. */
FVM_Result pbjf_execute_typed(const PbjfOp *op, float registers[][PBJF_LANES],
    long integers[][PBJF_LANES]);


/* EN: Mark provably unread padding-derived scalar results in a validated plan.
 * RU: Отметить доказанно нечитаемые скалярные результаты дополнения в проверенном плане.
 */
FVM_Result pbjf_prepare_padding(FVM_PbjFloatPlan *plan, FVM_PbjPreparePoll poll, void *opaque);


/* EN: Decode record into op against initialized channel masks, updating
 * initialized only on success. Reject unknown semantics before execution.
 * RU: Декодировать record в op с масками initialized; обновить initialized
 * только при успехе. Неизвестная семантика отвергается до исполнения.
 */
FVM_Result pbjf_decode(const FVM_PbjRecord *record, unsigned char *initialized,
                       unsigned char *int_initialized, PbjfOp *op);

/* EN: Temporary branch compilation state; frame allocation is lazy and owned.
 * RU: Временное состояние компиляции ветвей; кадры выделяются по необходимости. */
typedef struct PbjfFlowFrame PbjfFlowFrame;
typedef struct PbjfFlow {
    PbjfFlowFrame *frames;       /* EN: Owned branch snapshots; RU: собственные снимки ветвей. */
    size_t depth;                /* EN: Open IFs; RU: открытые IF. */
} PbjfFlow;


/* EN: Decode IF/ELSE/ENDIF with forward jumps and intersect lane assignments.
 * RU: Декодировать IF/ELSE/ENDIF с прямыми переходами и пересечением инициализации. */
FVM_Result pbjf_flow_control(const FVM_PbjRecord *record, PbjfFlow *flow,
    unsigned char *initialized, unsigned char *int_initialized, PbjfOp *ops, size_t pc);


/* EN: Release temporary branch snapshots on any compilation outcome.
 * RU: Освободить снимки ветвей при любом результате компиляции. */
void pbjf_flow_destroy(PbjfFlow *flow);


/* EN: Decode scalar conditional select with broadcast and bank validation.
 * RU: Декодировать скалярный условный выбор с размножением и проверкой банка. */
FVM_Result pbjf_decode_select(const FVM_PbjRecord *record, unsigned char *initialized,
    unsigned char *int_initialized, PbjfOp *op);


/* EN: Evaluate a validated SELECT, snapshotting the chosen value before writes.
 * RU: Исполнить проверенный SELECT, сохраняя выбранное значение до записи. */
void pbjf_execute_select(const PbjfOp *op, float registers[][PBJF_LANES],
    long integers[][PBJF_LANES]);


/* EN: Decode a supported two-coordinate sample against the texture table.
 * RU: Декодировать допущенную выборку двух координат по таблице текстур. */
FVM_Result pbjf_decode_sample(const FVM_PbjRecord *record, unsigned char *initialized,
    const unsigned char *textures, PbjfOp *op);

#endif
