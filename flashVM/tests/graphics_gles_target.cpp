/* Copyright (c) 2026 bhgv
 * EN: Real GLES framebuffer checks for paired RGBA8 and D24S8 publication,
 * winding, scissors, blending, stencil reads and failure after color transfer.
 * RU: Проверка реального буфера GLES, общей публикации RGBA8 и D24S8,
 * обхода, отсечения, смешивания, чтения трафарета и сбоя после чтения цвета.
 */
#include "../src/capi/gles/target.hpp"
#include "flashvm/graphics_multisample.h"
extern "C"
{
#include "../src/capi/graphics_depth_private.h"
#include "../src/capi/graphics_stencil_private.h"
}
#include <cstdio>
#include <cstdlib>

namespace
{

const unsigned int Side = 128;                   /* Power-of-two rows / Строки по степени двойки. */
const unsigned int Count = Side * Side;           /* Pixels per case / Пикселей на случай. */
const unsigned int Channels = 4;                  /* RGBA components / Компоненты RGBA. */
const unsigned int FirstX = 30;                   /* Inclusive scissor / Начало отсечения. */
const unsigned int LastX = 80;                    /* Exclusive scissor / Конец отсечения. */
const unsigned int NearBit = 2;                   /* Two of every four / Два из четырёх. */
const unsigned long NearDepth = 0x200000UL;       /* Occluder / Ближняя преграда. */
const unsigned long DrawnDepth = 0x400000UL;      /* Window Z = 0.25 / Глубина 0,25. */
const unsigned int DepthStep = 1699;              /* Odd D24 stride / Нечётный шаг D24. */
const int NoDriver = 77;                          /* Optional runtime / Дополнительная среда. */


/* EN: One state transition per pass. The same context must reset prior state.
 * RU: Смена одного условия за проход. Контекст должен сбросить прежнее состояние. */
enum Pass
{
    RoundTrip,       /* No geometry / Без геометрии. */
    Front,           /* Positive screen area / Положительная площадь. */
    Back,            /* Negative screen area / Отрицательная площадь. */
    CullFront,       /* Drop front / Отсечь лицевые. */
    RedScissor,      /* Red only in a strip / Только красный в полосе. */
    Stencil,         /* Read low bit / Проверить младший бит. */
    Add,             /* One plus one / Сложение. */
    ReadOnly,        /* Color without depth write / Цвет без записи глубины. */
    LateFailure,     /* Fail after color / Отказ после цвета. */
    StencilWrite,    /* Defer writable S8 / Передать запись S8 на CPU. */
    Multisample,     /* Reject 2x / Отказ от двух проб. */
    NoDepth,         /* No D24S8 attachment / Без D24S8. */
    EndPass          /* Exclusive limit / Верхняя граница. */
};


/* EN: Hide optional extensions in a local dispatch to exercise portable depth.
 * RU: Скрыть расширения в локальной таблице для проверки переносимого чтения. */
const GLubyte *GL_APIENTRY no_extension(GLenum, GLuint)
{
    return reinterpret_cast<const GLubyte *>("");
}


/* EN: Simulate a driver refusing the second program after drawing succeeds.
 * RU: Имитировать отказ драйвера создать вторую программу после рисования. */
GLuint GL_APIENTRY no_program()
{
    return 0;
}


/* EN: Refuse creation of an encoder shader after allocating its program.
 * RU: Имитировать отказ создать шейдер, когда программа уже выделена. */
GLuint GL_APIENTRY no_shader(GLenum)
{
    return 0;
}


PFNGLDELETEPROGRAMPROC realDelete; /* Original dispatch in single-threaded test / Исходный вызов теста. */
GLuint deletedProgram;             /* Released on link failure / Освобождена при ошибке сборки. */


/* EN: Observe program cleanup on the forced failure and forward to the driver.
 * RU: Проверить удаление программы при отказе и передать команду драйверу. */
void GL_APIENTRY record_delete(GLuint program)
{
    deletedProgram = program;
    realDelete(program);
}


/* EN: Attach one fixed source to the test program. Return false on compile
 * failure. The program holds the shader reference until the end of draw.
 * RU: Присоединить фиксированный текст к программе. При ошибке компиляции
 * вернуть false. Ссылка живёт до конца рисования. */
bool attach(const FvmGl &gl, GLuint program, GLenum stage, const char *text)
{
    const GLuint shader = gl.glCreateShader(stage);
    if (!shader)
    {
        return false;
    }
    gl.glShaderSource(shader, 1, &text, NULL);
    gl.glCompileShader(shader);
    GLint valid = GL_FALSE;
    gl.glGetShaderiv(shader, GL_COMPILE_STATUS, &valid);
    if (valid)
    {
        gl.glAttachShader(program, shader);
    }
    gl.glDeleteShader(shader);
    return valid != GL_FALSE;
}


/* EN: Draw one oversized triangle in the selected winding. The flat color
 * avoids half-byte rounding ties. Release all names even on failure.
 * RU: Нарисовать большой треугольник с заданным обходом. Цвет не попадает
 * на границу округления. Освободить ресурсы и при ошибке. */
bool draw(const FvmGl &gl, bool reverse)
{
    static const char vertex[] = /* Use gl_VertexID instead of client arrays / Без клиентских массивов. */
        "#version 300 es\n"
        "uniform int flip;\n"
        "void main() {\n"
        "    vec2 p = vec2(gl_VertexID == 1 ? 3.0 : -1.0, gl_VertexID == 2 ? 3.0 : -1.0);\n"
        "    gl_Position = vec4(flip == 1 ? p.yx : p, -0.5, 1.0);\n"
        "}\n";
    static const char fragment[] = /* Expected 191,64,32,255 / Ожидается 191,64,32,255. */
        "#version 300 es\n"
        "precision highp float;\n"
        "out vec4 color;\n"
        "void main() { color = vec4(0.75, 0.25, 0.125, 1.0); }\n";
    const GLuint program = gl.glCreateProgram();
    GLint valid = GL_FALSE;
    if (program && attach(gl, program, GL_VERTEX_SHADER, vertex) &&
        attach(gl, program, GL_FRAGMENT_SHADER, fragment))
    {
        gl.glLinkProgram(program);
        gl.glGetProgramiv(program, GL_LINK_STATUS, &valid);
    }
    if (valid)
    {
        gl.glUseProgram(program);
        gl.glUniform1i(gl.glGetUniformLocation(program, "flip"), reverse ? 1 : 0);
        gl.glDrawArrays(GL_TRIANGLES, 0, FVM_DRAW_TRIANGLE_VERTICES);
        gl.glUseProgram(0);
    }
    gl.glDeleteProgram(program);
    return valid && gl.glGetError() == GL_NO_ERROR;
}


/* EN: Generate deterministic original depth for the given pass and pixel.
 * RU: Получить исходную глубину по номеру прохода и пикселя. */
unsigned long original(Pass pass, unsigned int pixel)
{
    if (pass == RoundTrip)
    {
        return (pixel * DepthStep) & FVM_DRAW_DEPTH_MAX;
    }
    return (pixel & NearBit) ? NearDepth : FVM_DRAW_DEPTH_MAX;
}


/* EN: Decide color coverage independently of the driver, including rejections.
 * RU: Определить ожидаемое покрытие независимо от драйвера с учётом отказов. */
bool painted(Pass pass, unsigned int pixel)
{
    if (pass == NoDepth)
    {
        return true;
    }
    if ((pixel & NearBit) || pass == RoundTrip || pass == Back || pass == CullFront ||
        pass == LateFailure || pass == StencilWrite || pass == Multisample)
    {
        return false;
    }
    if (pass == RedScissor)
    {
        return pixel % Side >= FirstX && pixel % Side < LastX;
    }
    return pass != Stencil || (pixel & 1U);
}


/* EN: Verify every byte. Only newly rasterized depth may differ by one
 * quantization step. Depth not written by this pass must be identical.
 * RU: Проверить все байты. Шаг квантования допускается только для новой
 * глубины. Неизменённые значения глубины должны совпасть точно. */
bool check(Pass pass, const unsigned char *color, const unsigned char *depth)
{
    for (unsigned int i = 0; i < Count; ++i)
    {
        const bool changed = painted(pass, i);
        const bool whole = changed && pass != RedScissor;
        const bool write = changed && pass != ReadOnly && pass != NoDepth;
        const unsigned long expected = write ? DrawnDepth : original(pass, i);
        const unsigned long actual = fvm_draw_depth_read(depth);
        const unsigned long delta = actual > expected ? actual - expected : expected - actual;
        if (delta > (write ? 1UL : 0UL) || depth[FVM_DRAW_STENCIL_OFFSET] != static_cast<unsigned char>(i) ||
            color[0] != (changed ? (pass == Add ? 214 : 191) : 23) ||
            color[1] != (whole ? (pass == Add ? 95 : 64) : 31) ||
            color[2] != (whole ? (pass == Add ? 73 : 32) : 41) || color[3] != 255)
        {
            std::fprintf(stderr, "pass %d pixel %u RGBA=%u,%u,%u,%u D24=%lu expected=%lu S8=%u\n",
                pass, i, color[0], color[1], color[2], color[3], actual, expected, depth[FVM_DRAW_STENCIL_OFFSET]);
            return false;
        }
        color += Channels;
        depth += FVM_DRAW_DEPTH_STRIDE;
    }
    return true;
}


/* EN: Set the requested pipeline and stencil state over an initialized target.
 * RU: Настроить конвейер и трафарет на подготовленной цели для прохода. */
void setup(Pass pass, FvmDrawTarget &target)
{
    target.state.depth_test = pass != NoDepth;
    target.state.depth_write = pass != ReadOnly && pass != NoDepth;
    target.state.compare = FVM_GRAPHICS_COMPARE_LESS;
    if (pass == Front || pass == Back)
    {
        target.state.cull = FVM_GRAPHICS_CULL_BACK;
    }
    if (pass == CullFront)
    {
        target.state.cull = FVM_GRAPHICS_CULL_FRONT;
    }
    if (pass == RedScissor)
    {
        target.state.scissor_enabled = 1;
        target.state.scissor.x = FirstX;
        target.state.scissor.width = LastX - FirstX;
        target.state.color_mask = FVM_GRAPHICS_WRITE_RED;
    }
    if (pass == Stencil)
    {
        target.stencil.front.compare = FVM_GRAPHICS_COMPARE_EQUAL;
        target.stencil.read_mask = 1;
        target.stencil.reference = 1;
    }
    if (pass == StencilWrite)
    {
        target.stencil.front.both_pass = FVM_GRAPHICS_STENCIL_SET;
    }
    if (pass == Add)
    {
        target.state.blend = static_cast<FVM_GraphicsBlend>(FVM_GRAPHICS_BLEND_FACTORS_BASE +
            FVM_GRAPHICS_FACTOR_ONE * FVM_GRAPHICS_FACTOR_COUNT + FVM_GRAPHICS_FACTOR_ONE);
    }
}


/* EN: Exercise one pass in a borrowed current context, overriding only the
 * local dispatch for forced portable readback and controlled failure.
 * RU: Выполнить один проход в активном контексте. Для переносимого чтения
 * и управляемой ошибки подменять функции только в локальной таблице. */
bool run(FvmGl gl, Pass pass, bool portable, FvmGlesDepthCache &cache)
{
    unsigned char rgba[Count * Channels];
    unsigned char depth[Count * FVM_DRAW_DEPTH_STRIDE];
    FvmDrawTarget target = FvmDrawTarget();
    target.width = Side;
    target.height = Side;
    target.pixels = rgba;
    target.depth = pass == NoDepth ? NULL : depth;
    target.sample_count = pass == Multisample ? FVM_GRAPHICS_REFERENCE_SAMPLE_2 : FVM_GRAPHICS_REFERENCE_SAMPLE_1;
    target.color_mask = 1;
    if (fvm_graphics_pipeline_init(&target.state, Side, Side) != FVM_OK)
    {
        return false;
    }
    fvm_draw_stencil_reset(&target.stencil);
    setup(pass, target);
    for (unsigned int i = 0; i < Count; ++i)
    {
        unsigned char *pixel = rgba + i * Channels;
        pixel[0] = 23;
        pixel[1] = 31;
        pixel[2] = 41;
        pixel[3] = 255;
        fvm_draw_depth_write(depth + i * FVM_DRAW_DEPTH_STRIDE, original(pass, i));
        depth[i * FVM_DRAW_DEPTH_STRIDE + FVM_DRAW_STENCIL_OFFSET] = static_cast<unsigned char>(i);
    }
    FvmGlesDepthCache cold = FvmGlesDepthCache();
    FvmGlesTarget state = FvmGlesTarget();
    state.cache = pass == LateFailure ? &cold : &cache;
    const bool ready = fvm_gles_begin_target(&gl, &target, &state);
    bool ok = !ready && (pass == StencilWrite || pass == Multisample);
    if (ready && pass != StencilWrite && pass != Multisample && (pass == RoundTrip || draw(gl, pass == Back)))
    {
        if (portable || pass == LateFailure)
        {
            gl.glGetStringi = no_extension;
        }
        if (pass == LateFailure)
        {
            realDelete = gl.glDeleteProgram;
            deletedProgram = 0;
            gl.glCreateShader = no_shader;
            gl.glDeleteProgram = record_delete;
        }
        else if (pass == Front)
        {
            gl.glCreateProgram = no_program;
        }
        ok = fvm_gles_read_target(&gl, &target, &state) == (pass != LateFailure);
        if (pass == LateFailure)
        {
            ok = ok && deletedProgram != 0 && cold.program == 0;
        }
        if (pass == RoundTrip)
        {
            ok = ok && cache.checked && (!portable || (!cache.direct && cache.program));
        }
    }
    fvm_gles_release_target(&gl, &state);
    fvm_gles_release_depth_cache(&gl, &cold);
    return ok && gl.glGetError() == GL_NO_ERROR && check(pass, rgba, depth);
}

}


/* EN: Skip only if a real driver cannot be opened. Test each pass twice,
 * once with advertised extensions and once on the GLES 3.0 core path.
 * RU: Пропустить лишь при отсутствии рабочего драйвера. Все проверки
 * выполнить с расширениями драйвера и на базовом пути GLES 3.0. */
int main()
{
    char reason[256];
    FvmEgl *owner = fvm_egl_open(reason, sizeof(reason));
    if (!owner)
    {
        std::printf("GLES target unavailable: %s\n", reason);
        return NoDriver;
    }
    bool ok = fvm_egl_enter(owner);
    if (ok)
    {
        const FvmGl *gl = fvm_egl_gl(owner);
        FvmGlesDepthCache native = FvmGlesDepthCache();
        FvmGlesDepthCache portable = FvmGlesDepthCache();
        for (int pass = RoundTrip; ok && pass != EndPass; ++pass)
        {
            ok = run(*gl, static_cast<Pass>(pass), false, native) &&
                run(*gl, static_cast<Pass>(pass), true, portable);
            if (!ok)
            {
                std::fprintf(stderr, "GLES target failed in pass %d\n", pass);
            }
        }
        fvm_gles_release_depth_cache(gl, &native);
        fvm_gles_release_depth_cache(gl, &portable);
        ok = ok && !native.checked && !portable.program && gl->glGetError() == GL_NO_ERROR;
        fvm_egl_leave(owner);
    }
    std::printf("GLES framebuffer %s on %s\n", ok ? "PASS" : "FAIL", fvm_egl_renderer(owner));
    fvm_egl_close(owner);
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
