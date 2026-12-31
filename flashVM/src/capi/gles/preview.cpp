/* Copyright (c) 2026 bhgv
 * EN: Persistent model VBO, GPU camera/lighting and one RGBA framebuffer read.
 * RU: Постоянный VBO модели, камера/освещение на GPU и одно чтение RGBA.
 */
#include "preview.hpp"
#include <cstring>
#include <cstdlib>

namespace
{
/* EN: The original viewer uses a camera at z=4 and a two-sided diffuse light.
 * Clip Z=w-2 gives exactly its reciprocal-distance depth.
 * RU: Исходная камера в z=4 и двустороннее освещение. Z=w-2 сохраняет глубину. */
const char Vertex[] =
    "#version 300 es\n"
    "precision highp float;\n"
    "layout(location=0) in vec3 position;\n"
    "layout(location=1) in vec3 normal;\n"
    "layout(location=2) in vec3 rgb;\n"
    "uniform vec4 rows[3];\n"
    "uniform vec4 viewport;\n"
    "uniform int wire;\n"
    "flat out vec3 shade;\n"
    "void main(){\n"
    "  vec3 p=vec3(dot(rows[0].xyz,position),dot(rows[1].xyz,position),dot(rows[2].xyz,position));\n"
    "  vec3 n=vec3(dot(rows[0].xyz,normal),dot(rows[1].xyz,normal),dot(rows[2].xyz,normal));\n"
    "  float w=4.0-p.z;\n"
    "  gl_Position=vec4(p.x*viewport.x+w*viewport.z,p.y*viewport.y+w*viewport.w,w-2.0,w);\n"
    "  float light=0.53+0.47*abs(dot(n,vec3(-2.0,3.0,4.0)))/sqrt(29.0);\n"
    "  shade=wire!=0 ? vec3(123.0,230.0,237.0)/255.0 : floor(rgb*min(1.0,light))/255.0;\n"
    "}\n"; /* Model shader / Шейдер модели. */
const char Fragment[] =
    "#version 300 es\n"
    "precision highp float;\n"
    "flat in vec3 shade;\n"
    "out vec4 color;\n"
    "void main(){color=vec4(shade,1.0);}\n"; /* Opaque face / Непрозрачная грань. */


/* EN: Attach a compiled shader to a program owned by the active context.
 * RU: Присоединить собранный шейдер к программе активного контекста. */
bool attach(const FvmGl *gl, GLuint program, GLenum stage, const char *source)
{
    const GLuint shader = gl->glCreateShader(stage);
    if (!shader)
    {
        return false;
    }
    GLint ok = GL_FALSE;
    gl->glShaderSource(shader, 1, &source, 0);
    gl->glCompileShader(shader);
    gl->glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (ok == GL_TRUE)
    {
        gl->glAttachShader(program, shader);
    }
    gl->glDeleteShader(shader);
    return ok == GL_TRUE;
}


/* EN: Compile once per EGL generation. Failed names are released by caller.
 * RU: Собрать один раз на поколение EGL. Имена при отказе удаляет вызывающий. */
bool program(const FvmGl *gl, FvmGlesPreview &cache)
{
    if (cache.program)
    {
        return true;
    }
    cache.program = gl->glCreateProgram();
    if (!cache.program || !attach(gl, cache.program, GL_VERTEX_SHADER, Vertex) ||
        !attach(gl, cache.program, GL_FRAGMENT_SHADER, Fragment))
    {
        return false;
    }
    gl->glLinkProgram(cache.program);
    GLint ok = GL_FALSE;
    gl->glGetProgramiv(cache.program, GL_LINK_STATUS, &ok);
    if (ok != GL_TRUE)
    {
        return false;
    }
    cache.rows_uniform = gl->glGetUniformLocation(cache.program, "rows[0]");
    cache.viewport_uniform = gl->glGetUniformLocation(cache.program, "viewport");
    cache.wire_uniform = gl->glGetUniformLocation(cache.program, "wire");
    return cache.rows_uniform >= 0 && cache.viewport_uniform >= 0 && cache.wire_uniform >= 0;
}


/* EN: Upload only on a changed revision; the VBO owns copied vertices.
 * RU: Загружать только новую ревизию; VBO хранит копию вершин. */
bool geometry(const FvmGl *gl, FvmGlesPreview &cache,
    const FvmPreviewVertex *vertices, size_t count, uint64_t revision)
{
    if (!cache.array)
    {
        gl->glGenVertexArrays(1, &cache.array);
        gl->glGenBuffers(1, &cache.buffer);
    }
    if (!cache.array || !cache.buffer)
    {
        return false;
    }
    gl->glBindVertexArray(cache.array);
    const size_t bytes = count * sizeof(*vertices);
    if (cache.count != count || cache.revision != revision ||
        (!revision && (!cache.shadow || std::memcmp(cache.shadow, vertices, bytes))))
    {
        FvmPreviewVertex *copy = 0;
        if (!revision)
        {
            copy = static_cast<FvmPreviewVertex *>(std::malloc(bytes));
            if (!copy)
            {
                return false;
            }
            std::memcpy(copy, vertices, bytes);
        }
        gl->glBindBuffer(GL_ARRAY_BUFFER, cache.buffer);
        gl->glBufferData(GL_ARRAY_BUFFER, count * sizeof(*vertices), vertices, GL_STATIC_DRAW);
        const size_t offsets[3] = {offsetof(FvmPreviewVertex, position),
            offsetof(FvmPreviewVertex, normal), offsetof(FvmPreviewVertex, color)};
        for (GLuint i = 0; i < 3; ++i)
        {
            gl->glEnableVertexAttribArray(i);
            gl->glVertexAttribPointer(i, 3, GL_FLOAT, GL_FALSE, sizeof(*vertices),
                reinterpret_cast<const void *>(offsets[i]));
        }
        if (gl->glGetError() != GL_NO_ERROR)
        {
            std::free(copy);
            return false;
        }
        std::free(cache.shadow);
        cache.shadow = copy;
        cache.count = count;
        cache.revision = revision;
        if (cache.geometry_uploads != SIZE_MAX)
        {
            ++cache.geometry_uploads;
        }
    }
    return true;
}


/* EN: Upload two indices per edge, only when the expanded corner count
 * changes. The active VAO owns the binding; vertices remain in the same VBO.
 * RU: Загрузить по два индекса ребра только при смене числа углов.
 * Привязка принадлежит активному VAO, вершины остаются в том же VBO. */
bool edges(const FvmGl *gl, FvmGlesPreview &cache, size_t count)
{
    if (cache.edges && cache.edge_corners == count)
    {
        return true;
    }
    if (!cache.edges)
    {
        gl->glGenBuffers(1, &cache.edges);
    }
    if (!cache.edges)
    {
        return false;
    }
    uint16_t *indices = static_cast<uint16_t *>(std::malloc(count * 2U * sizeof(uint16_t)));
    if (!indices)
    {
        return false;
    }
    for (size_t i = 0; i < count; i += 3)
    {
        indices[2*i] = static_cast<uint16_t>(i);
        indices[2*i+1] = static_cast<uint16_t>(i+1);
        indices[2*i+2] = static_cast<uint16_t>(i+1);
        indices[2*i+3] = static_cast<uint16_t>(i+2);
        indices[2*i+4] = static_cast<uint16_t>(i+2);
        indices[2*i+5] = static_cast<uint16_t>(i);
    }
    gl->glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, cache.edges);
    gl->glBufferData(GL_ELEMENT_ARRAY_BUFFER, count*2U*sizeof(uint16_t), indices, GL_STATIC_DRAW);
    std::free(indices);
    if (gl->glGetError() != GL_NO_ERROR)
    {
        return false;
    }
    cache.edge_corners = count;
    return true;
}


/* EN: Initialize the known background without reading any GPU pixels.
 * RU: Заполнить известный фон без чтения пикселей GPU. */
void background(unsigned int width, unsigned int height, bool transparent, unsigned char *pixels)
{
    const size_t bytes = static_cast<size_t>(width)*height*4U;
    std::memset(pixels, 0, bytes);
    if (!transparent)
    {
        for (size_t i = 3; i < bytes; i += 4)
        {
            pixels[i] = 255;
        }
    }
}


/* EN: Transfer only a trusted conservative rectangle. The full caller
 * scratch becomes the top-down image, including a known clear color.
 * Pack directly at the destination stride; restore GL pack row length.
 * RU: Прочитать только проверенную консервативную область. Вся рабочая
 * копия становится изображением сверху вниз с известным цветом очистки.
 * Читать с шагом строки цели; восстановить GL pack row length. */
bool readback(const FvmGl *gl, unsigned int width, unsigned int height,
    bool transparent, const FvmPreviewRect &region, unsigned char *pixels)
{
    const size_t stride = static_cast<size_t>(width)*4U;
    const unsigned int columns = region.right-region.left;
    const unsigned int rows = region.bottom-region.top;
    if (columns != width || rows != height)
    {
        background(width, height, transparent, pixels);
    }
    if (columns && rows)
    {
        unsigned char *start = pixels + region.top*stride + region.left*4U;
        gl->glPixelStorei(GL_PACK_ALIGNMENT, 1);
        gl->glPixelStorei(GL_PACK_ROW_LENGTH, width);
        gl->glReadPixels(region.left, height-region.bottom, columns, rows, GL_RGBA,
            GL_UNSIGNED_BYTE, start);
        gl->glPixelStorei(GL_PACK_ROW_LENGTH, 0);
        if (gl->glGetError() != GL_NO_ERROR)
        {
            return false;
        }
        const size_t bytes = static_cast<size_t>(columns)*4U;
        for (unsigned int y = 0; y < rows/2U; ++y)
        {
            unsigned char *top = start+y*stride;
            unsigned char *bottom = start+(rows-1U-y)*stride;
            for (size_t x = 0; x < bytes; ++x)
            {
                const unsigned char value = top[x];
                top[x] = bottom[x];
                bottom[x] = value;
            }
        }
    }
    return gl->glGetError() == GL_NO_ERROR;
}


/* EN: Allocate one complete color/depth target on first use or resize.
 * RU: Создать цель с цветом и глубиной при первом выводе или смене размеров. */
bool target(const FvmGl *gl, FvmGlesPreview &cache, unsigned int width, unsigned int height)
{
    if (!cache.framebuffer)
    {
        gl->glGenFramebuffers(1, &cache.framebuffer);
        gl->glGenTextures(1, &cache.color);
        gl->glGenTextures(1, &cache.depth);
    }
    if (!cache.framebuffer || !cache.color || !cache.depth)
    {
        return false;
    }
    gl->glBindFramebuffer(GL_FRAMEBUFFER, cache.framebuffer);
    if (cache.width == width && cache.height == height)
    {
        return true;
    }
    gl->glActiveTexture(GL_TEXTURE0);
    gl->glBindTexture(GL_TEXTURE_2D, cache.color);
    gl->glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, 0);
    gl->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    gl->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    gl->glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, cache.color, 0);
    gl->glBindTexture(GL_TEXTURE_2D, cache.depth);
    gl->glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24, width, height, 0,
        GL_DEPTH_COMPONENT, GL_UNSIGNED_INT, 0);
    gl->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    gl->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    gl->glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, cache.depth, 0);
    const GLenum output = GL_COLOR_ATTACHMENT0;
    gl->glDrawBuffers(1, &output);
    gl->glReadBuffer(output);
    if (gl->glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE ||
        gl->glGetError() != GL_NO_ERROR)
    {
        return false;
    }
    cache.width = width;
    cache.height = height;
    return true;
}
}


/* EN/RU: Contract/Договор — preview.hpp. */
void fvm_gles_preview_release(const FvmGl *gl, FvmGlesPreview &cache)
{
    if (gl)
    {
        if (cache.program)
        {
            gl->glDeleteProgram(cache.program);
        }
        gl->glDeleteVertexArrays(1, &cache.array);
        gl->glDeleteBuffers(1, &cache.buffer);
        gl->glDeleteBuffers(1, &cache.edges);
        gl->glDeleteFramebuffers(1, &cache.framebuffer);
        gl->glDeleteTextures(1, &cache.color);
        gl->glDeleteTextures(1, &cache.depth);
    }
    std::free(cache.shadow);
    std::memset(&cache, 0, sizeof(cache));
}


/* EN/RU: Contract/Договор — preview.hpp. */
bool fvm_gles_preview_draw(const FvmGl *gl, FvmGlesPreview &cache,
    const FvmPreviewVertex *vertices, size_t count, const FvmPreviewCamera &camera,
    unsigned int width, unsigned int height, bool transparent, unsigned char *pixels, bool wire,
    const FvmPreviewRect *region, uint64_t revision)
{
    const FvmPreviewRect full = {0,0,width,height};
    const FvmPreviewRect &read = region ? *region : full;
    if (!width || !height || read.left > read.right || read.top > read.bottom ||
        read.right > width || read.bottom > height)
    {
        return false;
    }
    if (!count || count > FVM_PREVIEW_FACES*3U || count % 3U)
    {
        return false;
    }
    /* EN: Proven empty admission needs neither GPU storage nor a draw.
     * Preserve the retained cache for the next visible frame.
     * RU: Доказанно пустая область не требует памяти и вывода GPU.
     * Сохраняем кеш для следующего видимого кадра. */
    if (read.left == read.right || read.top == read.bottom)
    {
        background(width, height, transparent, pixels);
        cache.readback_pixels = 0;
        return true;
    }
    if (!program(gl, cache) || !geometry(gl, cache, vertices, count, revision) ||
        (wire && !edges(gl, cache, count)) || !target(gl, cache, width, height))
    {
        return false;
    }
    gl->glDisable(GL_BLEND);
    gl->glDisable(GL_CULL_FACE);
    /* EN: Clear and rasterize only pixels that can be read back. All other
     * scratch pixels receive the known background; the private FBO is not
     * visible to consumers. RU: Очищать и рисовать только область чтения;
     * остальные пиксели рабочей копии получают известный фон. FBO приватен. */
    const bool clipped = read.left || read.top || read.right != width || read.bottom != height;
    if (clipped)
    {
        gl->glEnable(GL_SCISSOR_TEST);
        gl->glScissor(read.left, height-read.bottom, read.right-read.left, read.bottom-read.top);
    }
    else
    {
        gl->glDisable(GL_SCISSOR_TEST);
    }
    gl->glDisable(GL_STENCIL_TEST);
    gl->glDisable(GL_DITHER);
    gl->glEnable(GL_DEPTH_TEST);
    gl->glDepthFunc(GL_LEQUAL);
    gl->glDepthMask(GL_TRUE);
    gl->glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    gl->glViewport(0, 0, width, height);
    gl->glClearColor(0, 0, 0, transparent ? 0.0f : 1.0f);
    gl->glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    gl->glUseProgram(cache.program);
    const float viewport[4] = {8.0f * camera.size / width, 8.0f * camera.size / height,
        2.0f * camera.x / width - 1.0f, 1.0f - 2.0f * camera.y / height};
    gl->glUniform4fv(cache.rows_uniform, 3, camera.rows[0]);
    gl->glUniform4fv(cache.viewport_uniform, 1, viewport);
    gl->glUniform1i(cache.wire_uniform, wire ? 1 : 0);
    if (wire)
    {
        /* EN: Show every edge, including behind other faces.
         * RU: Показать все рёбра, в том числе за другими гранями. */
        gl->glDisable(GL_DEPTH_TEST);
        gl->glDrawElements(GL_LINES, static_cast<GLsizei>(count*2U), GL_UNSIGNED_SHORT, 0);
    }
    else
    {
        gl->glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(count));
    }
    if (clipped)
    {
        gl->glDisable(GL_SCISSOR_TEST);
    }
    if (!readback(gl, width, height, transparent, read, pixels))
    {
        return false;
    }
    cache.readback_pixels = static_cast<size_t>(read.right-read.left)*(read.bottom-read.top);
    return true;
}
