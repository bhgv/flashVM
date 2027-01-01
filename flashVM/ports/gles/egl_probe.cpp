/* Copyright (c) 2026 bhgv
 * EN: Classify known software drivers and require real ES3 rendering plus readback.
 * RU: Распознавать программные драйверы и проверять ES3 отрисовкой и чтением пикселя.
 */
#include "egl_private.hpp"
#include <cstring>

#define FVM_EGL_FRAGMENT_BYTES 4     /* One RGBA8 pixel / Один пиксель RGBA8. */
#define FVM_EGL_FULL_CHANNEL 255     /* Unit intensity / Полная яркость канала. */
#define FVM_EGL_TRIANGLE_VERTICES 3  /* Procedural triangle / Вершины треугольника. */


/* EN: Detect ASCII letters adjacent to a short driver abbreviation.
 * RU: Отличать латинские буквы рядом с кратким именем драйвера. */
static bool ascii_letter(char value)
{
    return (value >= 'a' && value <= 'z') || (value >= 'A' && value <= 'Z');
}


/* EN: Match an ASCII lower-case marker inside a possibly layered renderer name.
 * For abbreviations, reject embedded words like Timewarp but admit WARP12.
 * RU: Искать строчную подстроку без учёта регистра в составном имени рендерера.
 * Сокращения не должны совпадать внутри слов типа Timewarp. WARP12 допустимо. */
static bool contains_marker(const char *text, const char *marker, bool abbreviated = false)
{
    const char *start = text;
    while (*text)
    {
        size_t index = 0;
        while (marker[index])
        {
            char value = text[index];
            if (value >= 'A' && value <= 'Z')
            {
                value = static_cast<char>(value - 'A' + 'a');
            }
            if (value != marker[index])
            {
                break;
            }
            ++index;
        }
        if (!marker[index] && (!abbreviated ||
            ((text == start || !ascii_letter(text[-1])) && !ascii_letter(text[index]))))
        {
            return true;
        }
        ++text;
    }
    return false;
}


/* EN: Match a complete extension token in a borrowed EGL string, possibly NULL.
 * RU: Найти полное имя расширения в заимствованной строке EGL или вернуть false при NULL. */
static bool has_extension(const char *list, const char *name)
{
    if (!list)
    {
        return false;
    }
    const size_t length = std::strlen(name);
    const char *found = std::strstr(list, name);
    while (found)
    {
        if ((found == list || found[-1] == ' ') && (!found[length] || found[length] == ' '))
        {
            return true;
        }
        found = std::strstr(found + length, name);
    }
    return false;
}


/* EN: Return the current display device's borrowed extension list when supported.
 * Use the active adapter, not the first member of a multi-GPU enumeration.
 * RU: Получить заимствованный список расширений устройства текущего дисплея.
 * На машине с несколькими GPU важен выбранный адаптер, а не первый в списке. */
static const char *device_extensions(const FvmEgl &owner)
{
    const FvmEglApi &api = owner.api;
    if (!api.queryDeviceStringEXT)
    {
        return NULL;
    }
    const char *client = api.queryString(EGL_NO_DISPLAY, EGL_EXTENSIONS);
    if (!has_extension(client, "EGL_EXT_device_base") && !has_extension(client, "EGL_EXT_device_query"))
    {
        return NULL;
    }
    const __eglMustCastToProperFunctionPointerType address = api.getProcAddress("eglQueryDisplayAttribEXT");
    PFNEGLQUERYDISPLAYATTRIBEXTPROC query;
    if (!address || sizeof(address) != sizeof(query))
    {
        return NULL;
    }
    std::memcpy(&query, &address, sizeof(query));
    EGLAttrib adapter = 0;
    if (!query(owner.display, EGL_DEVICE_EXT, &adapter) || !adapter)
    {
        return NULL;
    }
    return api.queryDeviceStringEXT(reinterpret_cast<EGLDeviceEXT>(adapter), EGL_EXTENSIONS);
}


/* EN: Classify a complete GL_RENDERER and optional device extensions before
 * truncating the diagnostic. An emulator can forward draws to a real GPU,
 * so only its underlying software renderer or an explicit device flag counts.
 * RU: Проверить полное имя GL_RENDERER и необязательные расширения устройства
 * до сокращения диагностики. Эмулятор может передавать вызовы реальному GPU,
 * поэтому учитывается программный драйвер внутри или явный флаг устройства. */
bool fvm_egl_software_driver(const char *name, const char *extensions)
{
    static const char *const markers[] = {
        "llvmpipe", "softpipe", "swrast", "swiftshader", "software", "lavapipe",
        "basic render driver", "basic display adapter", "microsoft basic render",
        "gdi generic", "mesa x11", "pixelflinger", "reference rasterizer"
    };
    if (!name || !*name || has_extension(extensions, "EGL_MESA_device_software"))
    {
        return true;
    }
    for (size_t i = 0; i < sizeof(markers) / sizeof(markers[0]); ++i)
    {
        if (contains_marker(name, markers[i]))
        {
            return true;
        }
    }
    return contains_marker(name, "warp", true) || contains_marker(name, "swr", true);
}


/* EN: Compile a fixed shader for the probe, attach to the borrowed program on
 * success and drop our reference either way. No user source reaches the driver.
 * RU: Собрать фиксированный шейдер, присоединить к программе при успехе и
 * отпустить свою ссылку в любом случае. Драйвер не получает код пользователя. */
static bool attach(const FvmGl &gl, GLuint program, GLenum stage, const char *source)
{
    const GLuint shader = gl.glCreateShader(stage);
    if (!shader)
    {
        return false;
    }
    GLint compiled = 0;
    gl.glShaderSource(shader, 1, &source, NULL);
    gl.glCompileShader(shader);
    gl.glGetShaderiv(shader, GL_COMPILE_STATUS, &compiled);
    if (compiled)
    {
        gl.glAttachShader(program, shader);
    }
    gl.glDeleteShader(shader);
    return compiled != 0;
}


/* EN: Link one procedural triangle, returning the owned program name or zero.
 * RU: Собрать программу треугольника, вернуть имя для удаления или ноль. */
static GLuint probe_program(const FvmGl &gl)
{
    static const char vertex[] =
        "#version 300 es\n"
        "void main() {\n"
        "  float x = gl_VertexID == 1 ? 3.0 : -1.0;\n"
        "  float y = gl_VertexID == 2 ? 3.0 : -1.0;\n"
        "  gl_Position = vec4(x, y, 0.0, 1.0);\n"
        "}\n";
    static const char fragment[] =
        "#version 300 es\n"
        "precision highp float;\n"
        "uniform int passIndex;\n"
        "out vec4 rgba;\n"
        "void main() {\n"
        "  rgba = passIndex == 0 ? vec4(1,0,1,1) : vec4(0,1,0,1);\n"
        "}\n";
    const GLuint program = gl.glCreateProgram();
    GLint linked = 0;
    if (program && attach(gl, program, GL_VERTEX_SHADER, vertex) &&
        attach(gl, program, GL_FRAGMENT_SHADER, fragment))
    {
        gl.glLinkProgram(program);
        gl.glGetProgramiv(program, GL_LINK_STATUS, &linked);
    }
    if (!linked)
    {
        gl.glDeleteProgram(program);
        return 0;
    }
    return program;
}


/* EN: Attach one caller-owned texture to the current framebuffer as a single pixel.
 * RU: Присоединить текстуру вызывающего размером один пиксель к текущей цели. */
static void attach_pixel(const FvmGl &gl, GLuint texture, GLenum attachment,
    GLint storage, GLenum format, GLenum type)
{
    gl.glBindTexture(GL_TEXTURE_2D, texture);
    gl.glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    gl.glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    gl.glTexImage2D(GL_TEXTURE_2D, 0, storage, FVM_EGL_PROBE_EDGE,
        FVM_EGL_PROBE_EDGE, 0, format, type, NULL);
    gl.glFramebufferTexture2D(GL_FRAMEBUFFER, attachment, GL_TEXTURE_2D, texture, 0);
}


/* EN: Draw magenta then green at equal depth. GL_LESS must reject green.
 * Read one pixel synchronously. Release temporary GL names on all paths.
 * RU: Нарисовать пурпурный и зелёный треугольники на равной глубине. GL_LESS
 * должен отсечь зелёный. Прочитать пиксель и всегда удалить временные объекты. */
static bool render_probe(const FvmGl &gl, GLuint program)
{
    const GLubyte expected[FVM_EGL_FRAGMENT_BYTES] = {
        FVM_EGL_FULL_CHANNEL, 0, FVM_EGL_FULL_CHANNEL, FVM_EGL_FULL_CHANNEL
    };
    GLubyte pixel[FVM_EGL_FRAGMENT_BYTES] = {0};
    GLuint framebuffer = 0;
    GLuint color = 0;
    GLuint depth = 0;
    gl.glGenFramebuffers(1, &framebuffer);
    gl.glGenTextures(1, &color);
    gl.glGenTextures(1, &depth);
    if (framebuffer && color && depth)
    {
        gl.glBindFramebuffer(GL_FRAMEBUFFER, framebuffer);
        attach_pixel(gl, color, GL_COLOR_ATTACHMENT0, GL_RGBA8, GL_RGBA, GL_UNSIGNED_BYTE);
        attach_pixel(gl, depth, GL_DEPTH_STENCIL_ATTACHMENT, GL_DEPTH24_STENCIL8,
            GL_DEPTH_STENCIL, GL_UNSIGNED_INT_24_8);
        const GLint pass = gl.glGetUniformLocation(program, "passIndex");
        if (pass >= 0 && gl.glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE)
        {
            gl.glViewport(0, 0, FVM_EGL_PROBE_EDGE, FVM_EGL_PROBE_EDGE);
            gl.glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
            gl.glEnable(GL_DEPTH_TEST);
            gl.glUseProgram(program);
            gl.glUniform1i(pass, 0);
            gl.glDrawArrays(GL_TRIANGLES, 0, FVM_EGL_TRIANGLE_VERTICES);
            gl.glUniform1i(pass, 1);
            gl.glDrawArrays(GL_TRIANGLES, 0, FVM_EGL_TRIANGLE_VERTICES);
            gl.glReadPixels(0, 0, FVM_EGL_PROBE_EDGE, FVM_EGL_PROBE_EDGE,
                GL_RGBA, GL_UNSIGNED_BYTE, pixel);
            gl.glUseProgram(0);
            gl.glDisable(GL_DEPTH_TEST);
        }
        gl.glBindFramebuffer(GL_FRAMEBUFFER, 0);
    }
    gl.glDeleteFramebuffers(1, &framebuffer);
    gl.glDeleteTextures(1, &color);
    gl.glDeleteTextures(1, &depth);
    return std::memcmp(pixel, expected, sizeof(pixel)) == 0;
}


/* EN/RU: See egl_private.hpp / См. egl_private.hpp. */
const char *fvm_egl_identify(FvmEgl &owner)
{
    const FvmGl &gl = owner.gl;
    GLint major = 0;
    gl.glGetIntegerv(GL_MAJOR_VERSION, &major);
    const char *name = reinterpret_cast<const char *>(gl.glGetString(GL_RENDERER));
    if (major < FVM_EGL_ES_MAJOR || !name || !*name || gl.glGetError() != GL_NO_ERROR)
    {
        return "Invalid GLES3 renderer";
    }
    owner.software = fvm_egl_software_driver(name, device_extensions(owner));
    size_t length = std::strlen(name);
    if (length >= sizeof(owner.renderer))
    {
        length = sizeof(owner.renderer) - 1;
    }
    std::memcpy(owner.renderer, name, length);
    owner.renderer[length] = 0;
    return NULL;
}


/* EN/RU: See egl_private.hpp / См. egl_private.hpp. */
const char *fvm_egl_probe(FvmEgl &owner, bool allowSoftware)
{
    const FvmGl &gl = owner.gl;
    const char *error = fvm_egl_identify(owner);
    if (error)
    {
        return error;
    }
    if (owner.software && !allowSoftware)
    {
        return NULL;
    }
    const GLuint program = probe_program(gl);
    if (!program)
    {
        return "GLES3 shader probe failed";
    }
    const bool success = render_probe(gl, program);
    gl.glDeleteProgram(program);
    if (!success || gl.glGetError() != GL_NO_ERROR)
    {
        return "GLES3 color or depth probe failed";
    }
    return NULL;
}
