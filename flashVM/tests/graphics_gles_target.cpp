/* Copyright (c) 2026 bhgv
 * EN: Real GLES framebuffer checks for paired RGBA8 and D24S8 publication,
 * winding, scissors, blending, stencil updates and failure after color transfer.
 * RU: Проверка реального буфера GLES, общей публикации RGBA8 и D24S8,
 * обхода, отсечения, смешивания, записи трафарета и сбоя после чтения цвета.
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
const unsigned int InitialAlpha = 213;           /* Detect hidden mask changes / Проверка маски цвета. */
const unsigned int Reference = 0x97;             /* Nonuniform stencil bits / Разные биты трафарета. */
const unsigned int ReadBits = 0x11;              /* Test two bits / Проверять два бита. */
const unsigned int WriteBits = 0xa5;             /* Preserve the other four / Сохранить четыре остальных. */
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
    ReadFailure,     /* Reject last S8 read / Отказ при последнем чтении S8. */
    Ambiguous,       /* Conflicting failure actions / Разные действия при двух отказах. */
    AmbiguousBack,   /* Conflict on the other face / Конфликт на обратной грани. */
    Multisample,     /* Reject 2x / Отказ от двух проб. */
    NoDepth,         /* No D24S8 attachment / Без D24S8. */
    StencilOnly,     /* Both faces, no depth test or write / Без проверки и записи глубины. */
    DepthAlways,     /* Mixed stencil results / Оба исхода проверки S8. */
    DepthNever,      /* S8 failure must not win / Отказ глубины имеет приоритет. */
    EqualFailures,   /* Both comparisons can fail / Обе проверки могут отказать. */
    StencilAlways,   /* Distinct depth failure / Особое действие при отказе глубины. */
    PartialMask,     /* Scissored partial updates / Ограниченная область и маска. */
    ZeroMask,        /* S8 writes disabled / Запись S8 отключена. */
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


PFNGLREADPIXELSPROC realRead; /* Forward all transfers / Реальное чтение. */
PFNGLGETERRORPROC realError;  /* Forward driver errors / Реальные ошибки. */
unsigned int readsLeft;       /* Last read triggers error / Сбой на последнем чтении. */
bool injected;                /* Error consumed / Ошибка получена. */


/* EN: Let the driver overwrite private staging storage before the injected error.
 * RU: Сначала дать драйверу перезаписать рабочую память и затем вернуть ошибку. */
void GL_APIENTRY observe_read(GLint x, GLint y, GLsizei w, GLsizei h, GLenum format, GLenum type, void *pixels)
{
    realRead(x, y, w, h, format, type, pixels);
    --readsLeft;
}


/* EN: Inject one error at the final transfer without affecting the real GL context.
 * RU: Подать одиночную ошибку после последнего чтения, не меняя состояние GL. */
GLenum GL_APIENTRY fail_last_read()
{
    const GLenum error = realError();
    if (error == GL_NO_ERROR && !readsLeft && !injected)
    {
        injected = true;
        return GL_INVALID_OPERATION;
    }
    return error;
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
    if (pass == RoundTrip || pass == StencilOnly)
    {
        return (pixel * DepthStep) & FVM_DRAW_DEPTH_MAX;
    }
    return (pixel & NearBit) ? NearDepth : FVM_DRAW_DEPTH_MAX;
}


/* EN: Derive one pixel's color coverage and new stencil byte by the CPU
 * rules. Depth failure takes precedence even if stencil would also fail.
 * RU: Получить покрытие и новый байт трафарета по правилам CPU. При
 * двойном отказе сначала обрабатывается непрохождение проверки глубины. */
bool painted(Pass pass, unsigned int pixel, const FvmDrawTarget &target, bool back, unsigned char &stencil)
{
    if (pass == RoundTrip || pass == Back || pass == CullFront || pass == LateFailure ||
        pass == ReadFailure || pass == Ambiguous || pass == AmbiguousBack || pass == Multisample)
    {
        return false;
    }
    if ((pass == RedScissor || pass == PartialMask) && (pixel % Side < FirstX || pixel % Side >= LastX))
    {
        return false;
    }
    const FVM_GraphicsStencilFaceState &face = back ? target.stencil.back : target.stencil.front;
    const bool depthOK = !target.state.depth_test ||
        fvm_draw_depth_compare(target.state.compare, DrawnDepth, original(pass, pixel));
    const bool stencilOK = fvm_draw_stencil_compare(&target.stencil, face.compare, stencil) != 0;
    fvm_draw_stencil_update(&target.stencil, !depthOK ? face.depth_fail :
        (stencilOK ? face.both_pass : face.stencil_fail), &stencil);
    return depthOK && stencilOK;
}


/* EN: Verify every byte. Only newly rasterized depth may differ by one
 * quantization step. Depth not written by this pass must be identical.
 * RU: Проверить все байты. Шаг квантования допускается только для новой
 * глубины. Неизменённые значения глубины должны совпасть точно. */
bool check(Pass pass, const FvmDrawTarget &target, const unsigned char *depth, bool back)
{
    const unsigned char *color = target.pixels;
    for (unsigned int i = 0; i < Count; ++i)
    {
        unsigned char stencil = static_cast<unsigned char>(i);
        const bool changed = painted(pass, i, target, back, stencil);
        const bool whole = changed && pass != RedScissor && pass != PartialMask;
        const bool write = changed && target.state.depth_write;
        const unsigned long expected = write ? DrawnDepth : original(pass, i);
        const unsigned long actual = fvm_draw_depth_read(depth);
        const unsigned long delta = actual > expected ? actual - expected : expected - actual;
        if (delta > (write ? 1UL : 0UL) || depth[FVM_DRAW_STENCIL_OFFSET] != stencil ||
            color[0] != (changed ? (pass == Add ? 214 : 191) : 23) ||
            color[1] != (whole ? (pass == Add ? 95 : 64) : 31) ||
            color[2] != (whole ? (pass == Add ? 73 : 32) : 41) || color[3] != (whole ? 255 : InitialAlpha))
        {
            std::fprintf(stderr, "pass %d pixel %u RGBA=%u,%u,%u,%u D24=%lu expected=%lu S8=%u expected=%u\n",
                pass, i, color[0], color[1], color[2], color[3], actual, expected, depth[FVM_DRAW_STENCIL_OFFSET], stencil);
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
    if (pass == RedScissor || pass == PartialMask)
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
    if (pass == Ambiguous || pass == AmbiguousBack)
    {
        FVM_GraphicsStencilFaceState &face = pass == Ambiguous ? target.stencil.front : target.stencil.back;
        face.compare = FVM_GRAPHICS_COMPARE_EQUAL;
        face.depth_fail = FVM_GRAPHICS_STENCIL_ZERO;
        face.stencil_fail = FVM_GRAPHICS_STENCIL_INVERT;
    }
    if (pass == LateFailure || pass == ReadFailure)
    {
        target.stencil.front.both_pass = FVM_GRAPHICS_STENCIL_INVERT;
    }
    if (pass == Add)
    {
        target.state.blend = static_cast<FVM_GraphicsBlend>(FVM_GRAPHICS_BLEND_FACTORS_BASE +
            FVM_GRAPHICS_FACTOR_ONE * FVM_GRAPHICS_FACTOR_COUNT + FVM_GRAPHICS_FACTOR_ONE);
    }
}


/* EN: Set the selected face independently. Exercise action on passing
 * pixels, failing pixels or both. The other face must keep the original S8.
 * RU: Настроить выбранную грань отдельно. Проверить действие при прохождении
 * и при отказе. Другая грань должна сохранять исходный байт S8. */
void setup_stencil(Pass pass, FvmDrawTarget &target, bool back, FVM_GraphicsStencilAction action)
{
    FVM_GraphicsStencilState &stencil = target.stencil;
    FVM_GraphicsStencilFaceState &face = back ? stencil.back : stencil.front;
    stencil.reference = Reference;
    stencil.read_mask = ReadBits;
    if (pass == PartialMask || pass == ZeroMask)
    {
        stencil.write_mask = pass == PartialMask ? WriteBits : 0U;
    }
    target.state.depth_test = pass != StencilOnly && pass != PartialMask;
    target.state.depth_write = pass != StencilOnly && pass != StencilAlways;
    if (pass == DepthAlways || pass == DepthNever)
    {
        target.state.compare = pass == DepthAlways ? FVM_GRAPHICS_COMPARE_ALWAYS : FVM_GRAPHICS_COMPARE_NEVER;
    }
    if (pass != StencilOnly && pass != StencilAlways)
    {
        face.compare = FVM_GRAPHICS_COMPARE_EQUAL;
    }
    const FVM_GraphicsStencilAction other =
        action == FVM_GRAPHICS_STENCIL_INVERT ? FVM_GRAPHICS_STENCIL_ZERO : FVM_GRAPHICS_STENCIL_INVERT;
    face.both_pass = pass == StencilOnly || pass == PartialMask ? action : other;
    face.depth_fail = pass == DepthAlways || pass == PartialMask ? other : action;
    face.stencil_fail = pass == DepthNever || pass == StencilAlways ? other : action;
}


/* EN: Exercise one pass in a borrowed current context, overriding only the
 * local dispatch for forced portable readback and controlled failure.
 * RU: Выполнить один проход в активном контексте. Для переносимого чтения
 * и управляемой ошибки подменять функции только в локальной таблице. */
bool run(FvmGl gl, Pass pass, bool portable, FvmGlesDepthCache &cache,
    bool back, FVM_GraphicsStencilAction action)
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
    if (pass >= StencilOnly)
    {
        setup_stencil(pass, target, back, action);
    }
    for (unsigned int i = 0; i < Count; ++i)
    {
        unsigned char *pixel = rgba + i * Channels;
        pixel[0] = 23;
        pixel[1] = 31;
        pixel[2] = 41;
        pixel[3] = InitialAlpha;
        fvm_draw_depth_write(depth + i * FVM_DRAW_DEPTH_STRIDE, original(pass, i));
        depth[i * FVM_DRAW_DEPTH_STRIDE + FVM_DRAW_STENCIL_OFFSET] = static_cast<unsigned char>(i);
    }
    FvmGlesDepthCache cold = FvmGlesDepthCache();
    FvmGlesTarget state = FvmGlesTarget();
    state.cache = pass == LateFailure ? &cold : &cache;
    if (portable || pass == LateFailure)
    {
        gl.glGetStringi = no_extension;
    }
    const bool reject = pass == Ambiguous || pass == AmbiguousBack || pass == Multisample;
    const bool ready = fvm_gles_begin_target(&gl, &target, &state);
    bool ok = !ready && reject;
    if (ready && !reject && (pass == RoundTrip || draw(gl, back)))
    {
        if (pass == LateFailure)
        {
            realDelete = gl.glDeleteProgram;
            deletedProgram = 0;
            gl.glCreateShader = no_shader;
            gl.glDeleteProgram = record_delete;
        }
        else if (pass == ReadFailure)
        {
            realRead = gl.glReadPixels;
            realError = gl.glGetError;
            readsLeft = cache.direct ? 2U : 3U;
            injected = false;
            gl.glReadPixels = observe_read;
            gl.glGetError = fail_last_read;
        }
        else if (pass == Front)
        {
            gl.glCreateProgram = no_program;
        }
        ok = fvm_gles_read_target(&gl, &target, &state) == (pass != LateFailure && pass != ReadFailure);
        if (pass == ReadFailure)
        {
            ok = ok && injected && !readsLeft && (cache.direct || cache.stencilProgram);
        }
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
    return ok && gl.glGetError() == GL_NO_ERROR && check(pass, target, depth, back);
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
            const int last = pass >= StencilOnly ? FVM_GRAPHICS_STENCIL_DECREMENT_WRAP : FVM_GRAPHICS_STENCIL_KEEP;
            const int faces = pass >= StencilOnly ? 2 : 1;
            for (int face = 0; ok && face < faces; ++face)
            {
                const bool back = face != 0 || pass == Back || pass == AmbiguousBack;
                for (int op = FVM_GRAPHICS_STENCIL_KEEP; ok && op <= last; ++op)
                {
                    const Pass test = static_cast<Pass>(pass);
                    const FVM_GraphicsStencilAction action = static_cast<FVM_GraphicsStencilAction>(op);
                    ok = run(*gl, test, false, native, back, action) &&
                        run(*gl, test, true, portable, back, action);
                    if (!ok)
                    {
                        std::fprintf(stderr, "GLES pass %d back=%d action=%d failed\n", pass, back, op);
                    }
                }
            }
        }
        fvm_gles_release_depth_cache(gl, &native);
        fvm_gles_release_depth_cache(gl, &portable);
        ok = ok && !native.checked && !portable.program && !native.stencilProgram &&
            !portable.stencilProgram && gl->glGetError() == GL_NO_ERROR;
        fvm_egl_leave(owner);
    }
    std::printf("GLES framebuffer %s on %s\n", ok ? "PASS" : "FAIL", fvm_egl_renderer(owner));
    fvm_egl_close(owner);
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
