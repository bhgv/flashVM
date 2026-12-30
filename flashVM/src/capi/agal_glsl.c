/* Copyright (c) 2026 bhgv
 * EN: Deterministic GLSL 1.20 / ESSL 1.00, 3.00 lowering from validated AGAL IR.
 * RU: Детерминированное понижение проверенного AGAL IR в GLSL 1.20 / ESSL 1.00, 3.00.
 */
#include "agal_private.h"
#include <stdio.h>
#include <string.h>


/* EN: Two-pass sink, counting when text is null. Bounded by the stage token cap.
 * RU: Двухпроходный приёмник, считает при text=null. Ограничен числом команд. */
typedef struct ShaderText
{
    char *text;  /* Caller buffer or null / Буфер или null. */
    size_t size; /* Count of bytes excluding NUL / Байты без NUL. */
    int es3;     /* Private draw dialect / Внутренний диалект рисования. */
} ShaderText;


/* EN: Track statically referenced uniform and attribute registers.
 * RU: Учесть статически используемые константы и атрибуты. */
typedef struct ShaderRegisters
{
    unsigned char attributes[FVM_GRAPHICS_AGAL_ATTRIBUTES]; /* va / Атрибуты. */
    unsigned char constants[FVM_GRAPHICS_AGAL2_VERTEX_CONSTANTS];   /* vc/fc / Константы. */
} ShaderRegisters;


#define GLSL_NAME_BYTES 96U /* Maximum generated operand string capacity / Размер имени. */


/* EN: Append a NUL-terminated literal; emission pass has sufficient capacity.
 * RU: Дописать строку с NUL; на проходе выдачи размер проверен. */
static void append(ShaderText *sink, const char *text)
{
    size_t size = strlen(text);
    if (sink->text)
    {
        memcpy(sink->text + sink->size, text, size);
    }
    sink->size += size;
}


/* EN: Assign deterministic register prefix for one validated bank.
 * RU: Назначить детерминированный префикс проверенного банка. */
static const char *prefix(unsigned int type, unsigned int stage)
{
    switch (type)
    {
    case AGAL_ATTRIBUTE:
        return "fvm_va";
    case AGAL_CONSTANT:
        return stage ? "fvm_fc" : "fvm_vc";
    case AGAL_VARYING:
        return "fvm_v";
    default: return "fvm_t";
    }
}


#include "agal_glsl_operands.inc"


/* EN: Append formatted source with optional spatial-only component selection.
 * RU: Дописать источник с возможным выбором только пространственных компонент. */
static void source_text(ShaderText *sink, const char *name, int xyz)
{
    if (xyz)
    {
        append(sink, "(");
    }
    append(sink, name);
    if (xyz)
    {
        append(sink, ").xyz");
    }
}


/* EN: Emit one variable declaration with deterministic type and bank/index.
 * RU: Выдать объявление переменной с детерминированным типом и номером. */
static void declaration(ShaderText *sink, const char *qualifier,
    const char *bank, unsigned int reg, int initialize)
{
    char name[GLSL_NAME_BYTES];
    sprintf(name, "%s%u", bank, reg);
    append(sink, qualifier);
    append(sink, "vec4 ");
    append(sink, name);
    append(sink, initialize ? " = vec4(0.0);\n" : ";\n");
}


/* EN: Emit only referenced shader inputs, then main locals. Use matching
 * mediump varyings in both ES stages to avoid precision linkage failures.
 * RU: Выдать используемые входы и локальные main. В обеих ES стадиях
 * varying mediump, чтобы избежать ошибки связывания точности. */
static void declarations(ShaderText *sink, const AgalPlan *plan, FVM_GraphicsShaderDialect dialect)
{
    ShaderRegisters registers;
    unsigned int i;
    unsigned int row;
    int es = dialect == FVM_GRAPHICS_ESSL_100;
    memset(&registers, 0, sizeof(registers));
    for (i = 0; i < plan->count; ++i)
    {
        const AgalInstruction *ins = plan->code + i;
        if (ins->opcode == AGAL_ELS || ins->opcode == AGAL_EIF)
        {
            continue;
        }
        mark(&registers, &ins->a, 0);
        if (ins->opcode >= AGAL_M33 && ins->opcode <= AGAL_M34)
        {
            for (row = 0; row < 4U; ++row)
            {
                if (ins->mask & (1U << row))
                {
                    mark(&registers, &ins->b, row);
                }
            }
        }
        else if (ins->opcode != AGAL_TEX && fvm_agal_arity(ins->opcode) == 2U)
        {
            mark(&registers, &ins->b, 0);
        }
    }
    if (sink->es3)
    {
        append(sink, "#version 300 es\nprecision highp float;\nprecision highp int;\n");
        if (plan->stage)
        {
            append(sink, "precision highp sampler2D;\nprecision highp samplerCube;\n");
            for (i = 0; i < FVM_GRAPHICS_AGAL2_COLOR_OUTPUTS; ++i)
            {
                if (plan->color_mask & (1U << i))
                {
                    char name[GLSL_NAME_BYTES];
                    sprintf(name, "layout(location=%u) out vec4 fvm_oc%u;\n", i, i);
                    append(sink, name);
                }
            }
        }
    }
    else
    {
        append(sink, es ? "#version 100\n" : "#version 120\n");
    }
    if (es && !sink->es3)
    {
        if (plan->derivatives)
        {
            append(sink, "#extension GL_OES_standard_derivatives : require\n");
        }
        if (plan->color_mask > 1U)
        {
            append(sink, "#extension GL_EXT_draw_buffers : require\n");
        }
        if (plan->writes_depth)
        {
            append(sink, "#extension GL_EXT_frag_depth : require\n");
        }
        append(sink, plan->stage ?
            "#ifdef GL_FRAGMENT_PRECISION_HIGH\nprecision highp float;\n#else\nprecision mediump float;\n#endif\n" :
            "precision highp float;\n");
    }
    for (i = 0; i < FVM_GRAPHICS_AGAL_ATTRIBUTES; ++i)
    {
        if (registers.attributes[i])
        {
            declaration(sink, sink->es3 ? "in " : "attribute ", "fvm_va", i, 0);
        }
    }
    if (plan->relative_constants)
    {
        char count[GLSL_NAME_BYTES];
        sprintf(count, "uniform vec4 fvm_vc[%u];\n", AGAL_PLAN_VERTEX_CONSTANTS(plan));
        append(sink, count);
        append(sink, "vec4 fvm_read_vc(float index, int displacement) {\n"
            "    float address = (index < 0.0 ? ceil(index) : floor(index)) + float(displacement);\n");
        sprintf(count, "    if (!(address >= 0.0 && address < %u.0)) return vec4(0.0);\n",
            AGAL_PLAN_VERTEX_CONSTANTS(plan));
        append(sink, count);
        append(sink, "    return fvm_vc[int(address)];\n}\n");
    }
    for (i = 0; !plan->relative_constants && i < (plan->stage ? AGAL_PLAN_FRAGMENT_CONSTANTS(plan) : AGAL_PLAN_VERTEX_CONSTANTS(plan)); ++i)
    {
        if (registers.constants[i])
        {
            declaration(sink, "uniform ", plan->stage ? "fvm_fc" : "fvm_vc", i, 0);
        }
    }
    for (i = 0; i < AGAL_PLAN_VARYINGS(plan); ++i)
    {
        if (plan->stage ? plan->reads[i] : plan->may_write[i])
        {
            const char *qualifier = es ? "varying mediump " : "varying ";
            if (sink->es3)
            {
                qualifier = plan->stage ? "in " : "out ";
            }
            declaration(sink, qualifier, "fvm_v", i, 0);
        }
    }
    for (i = 0; i < FVM_GRAPHICS_AGAL2_TEXTURE_SLOTS; ++i)
    {
        if (plan->samplers[i].faces)
        {
            char name[GLSL_NAME_BYTES];
            sprintf(name, "fvm_fs%u;\n", i);
            append(sink, plan->samplers[i].faces == FVM_GRAPHICS_TEXTURE_CUBE ?
                "uniform samplerCube " : "uniform sampler2D ");
            append(sink, name);
        }
    }
    append(sink, "void main() {\n");
    for (i = 0; i < AGAL_PLAN_TEMPS(plan); ++i)
    {
        declaration(sink, "    ", "fvm_t", i, 1);
    }
    append(sink, "    vec4 fvm_value;\n");
    if (!plan->stage)
    {
        for (i = 0; i < AGAL_PLAN_VARYINGS(plan); ++i)
        {
            if (plan->may_write[i])
            {
                char name[GLSL_NAME_BYTES];
                sprintf(name, "    fvm_v%u = vec4(0.0);\n", i);
                append(sink, name);
            }
        }
    }
}


/* EN: Emit a dot of two full or three-component expressions.
 * RU: Выдать скалярное произведение двух полных или трёхкомпонентных выражений. */
static void dot_text(ShaderText *sink, const char *a, const char *b, int xyz)
{
    append(sink, "dot(");
    source_text(sink, a, xyz);
    append(sink, ", ");
    source_text(sink, b, xyz);
    append(sink, ")");
}


/* EN: Emit matrix result, skipping unused rows and keeping source aliasing.
 * RU: Выдать результат матрицы, пропуская ненужные строки и сохраняя алиасинг. */
static void matrix(ShaderText *sink, const AgalInstruction *ins, const AgalPlan *plan, const char *a)
{
    unsigned int row;
    char b[GLSL_NAME_BYTES];
    append(sink, "vec4(");
    for (row = 0; row < 4U; ++row)
    {
        if (row)
        {
            append(sink, ", ");
        }
        if (ins->mask & (1U << row))
        {
            source_name(b, &ins->b, row, plan);
            dot_text(sink, a, b, ins->opcode == AGAL_M33);
        }
        else
        {
            append(sink, "0.0");
        }
    }
    append(sink, ")");
}


/* EN: Emit a simple unary/binary GLSL function over the source vectors.
 * RU: Выдать простую одно-/двухместную GLSL функцию над векторами. */
static void call(ShaderText *sink, const char *name, const char *a, const char *b)
{
    append(sink, name);
    append(sink, "(");
    append(sink, a);
    if (b)
    {
        append(sink, ", ");
        append(sink, b);
    }
    append(sink, ")");
}


#include "agal_glsl_expression.inc"

/* EN: Structured scalar comparisons preserve non-executed arms in GLSL.
 * RU: Структурные скалярные сравнения сохраняют неисполнение другой ветви. */
static void flow_text(ShaderText *sink, const AgalInstruction *ins, const AgalPlan *plan)
{
    static const char *const compare[] = {" == ", " != ", " >= ", " < "};
    char a[GLSL_NAME_BYTES], b[GLSL_NAME_BYTES];
    if (ins->opcode >= AGAL_ELS)
    {
        append(sink, ins->opcode == AGAL_ELS ? "    } else {\n" : "    }\n");
        return;
    }
    source_name(a, &ins->a, 0, plan);
    source_name(b, &ins->b, 0, plan);
    append(sink, "    if ((");
    append(sink, a);
    append(sink, ").x");
    append(sink, compare[ins->opcode - AGAL_IFE]);
    append(sink, "(");
    append(sink, b);
    append(sink, ").x) {\n");
}


/* EN: Emit one exact write mask after a temporary expression, or fragment kill.
 * RU: Выдать точную маску записи после временного выражения либо kill. */
static void instruction(ShaderText *sink, const AgalInstruction *ins, const AgalPlan *plan, FVM_GraphicsShaderDialect dialect)
{
    char a[GLSL_NAME_BYTES];
    char b[GLSL_NAME_BYTES];
    char dest[GLSL_NAME_BYTES];
    char mask[6];
    unsigned int i;
    unsigned int count = 1U;
    static const char lanes[] = "xyzw"; /* Destination component names / Компоненты. */
    unsigned int stage = plan->stage;
    if (ins->opcode >= AGAL_IFE && ins->opcode <= AGAL_EIF)
    {
        flow_text(sink, ins, plan);
        return;
    }
    source_name(a, &ins->a, 0, plan);
    if (ins->opcode == AGAL_KIL)
    {
        append(sink, "    if (any(lessThan(");
        append(sink, a);
        append(sink, ", vec4(0.0)))) discard;\n");
        return;
    }
    append(sink, "    fvm_value = ");
    if (ins->opcode == AGAL_TEX)
    {
        const AgalSampler *sampler = plan->samplers + ins->b.reg;
        int cube = sampler->faces == FVM_GRAPHICS_TEXTURE_CUBE;
        char name[GLSL_NAME_BYTES];
        append(sink, sink->es3 ? "texture(" : (cube ? "textureCube(" : "texture2D("));
        sprintf(name, "fvm_fs%u, (", (unsigned int)ins->b.reg);
        append(sink, name);
        append(sink, a);
        append(sink, cube ? ").xyz" : ").xy");
        if (ins->bias && (sink->es3 || sampler->mip != FVM_GRAPHICS_MIP_NONE))
        {
            /* EN: Locale-independent exact fractional bias / RU: Точный bias без locale. */
            sprintf(name, ", (%d.0 / 8.0)", (int)ins->bias);
            append(sink, name);
        }
        append(sink, ")");
    }
    else if (ins->opcode >= AGAL_M33 && ins->opcode <= AGAL_M34)
    {
        matrix(sink, ins, plan, a);
    }
    else
    {
        source_name(b, &ins->b, 0, plan);
        expression(sink, ins->opcode, a, b);
    }
    append(sink, ";\n    ");
    if (ins->type == AGAL_DEPTH)
    {
        append(sink, dialect == FVM_GRAPHICS_ESSL_100 ? "gl_FragDepthEXT" : "gl_FragDepth");
        append(sink, " = clamp(fvm_value.x, 0.0, 1.0);\n");
        return;
    }
    if (ins->type == AGAL_OUTPUT)
    {
        if (stage && sink->es3)
        {
            sprintf(dest, "fvm_oc%u", (unsigned int)ins->reg);
            append(sink, dest);
        }
        else if (stage && plan->color_mask > 1U)
        {
            sprintf(dest, "gl_FragData[%u]", (unsigned int)ins->reg);
            append(sink, dest);
        }
        else
        {
            append(sink, stage ? "gl_FragColor" : "gl_Position");
        }
    }
    else
    {
        sprintf(dest, "%s%u", prefix(ins->type, stage), (unsigned int)ins->reg);
        append(sink, dest);
    }
    mask[0] = '.';
    for (i = 0; i < 4U; ++i)
    {
        if (ins->mask & (1U << i))
        {
            mask[count++] = lanes[i];
        }
    }
    mask[count] = 0;
    append(sink, mask);
    append(sink, " = fvm_value");
    append(sink, mask);
    append(sink, ";\n");
}


/* EN: Count or write plan in the public dialect, or private ESSL3 for a draw.
 * Return bytes including NUL. Non-null text has the previously measured size.
 * RU: Посчитать или выдать план в общем диалекте или ESSL3 для вывода.
 * Вернуть байты с NUL. Непустой text имеет ранее измеренную длину. */
static size_t emit_plan(const AgalPlan *plan, FVM_GraphicsShaderDialect dialect, int es3, char *text)
{
    ShaderText sink;
    unsigned int i;
    sink.es3 = es3;
    sink.text = text;
    sink.size = 0;
    declarations(&sink, plan, dialect);
    for (i = 0; i < plan->count; ++i)
    {
        instruction(&sink, plan->code + i, plan, dialect);
    }
    if (es3 && !plan->stage)
    {
        /* EN: CPU row zero is the first GL readback row. Convert [0,w] to [-w,w].
         * RU: Первая строка чтения GL станет верхней строкой CPU. Z из [0,w] в [-w,w]. */
        append(&sink, "    gl_Position.y = -gl_Position.y;\n"
            "    gl_Position.z = 2.0 * gl_Position.z - gl_Position.w;\n");
    }
    append(&sink, "}\n");
    if (text)
    {
        text[sink.size] = 0;
    }
    return sink.size + 1U;
}


/* EN/RU: Contract/Договор — agal_private.h. */
size_t fvm_agal_glsl(const AgalPlan *plan, FVM_GraphicsShaderDialect dialect, char *text)
{
    return emit_plan(plan, dialect, 0, text);
}


/* EN/RU: Contract/Договор — agal_private.h. */
size_t fvm_agal_essl3(const AgalPlan *plan, char *text)
{
    return emit_plan(plan, FVM_GRAPHICS_GLSL_120, 1, text);
}
