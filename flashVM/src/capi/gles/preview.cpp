/* Copyright (c) 2026 bhgv
 * EN: Persistent model VBO, GPU camera/lighting and one RGBA framebuffer read.
 * RU: Постоянный VBO модели, камера/освещение на GPU и одно чтение RGBA.
 */
#include "preview.hpp"
#include "../../standard/bitmap_skin.hpp"
#include "preview_readback.hpp"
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
    "smooth out vec3 shade;\n"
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
    "smooth in vec3 shade;\n"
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


#include "preview_skin.inc"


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
        if (cache.geometry_uploads != static_cast<size_t>(-1))
        {
            ++cache.geometry_uploads;
        }
    }
    return true;
}


/* EN: The three edges of triangle i always reference corners 3i..3i+2.
 * Shorter meshes use a prefix of the same VAO index buffer.
 * RU: Рёбра треугольника i всегда используют углы 3i..3i+2.
 * Меньшим сеткам достаточно начала того же буфера индексов VAO. */
bool edges(const FvmGl *gl, FvmGlesPreview &cache, size_t count)
{
    if (cache.edges && cache.edge_corners >= count)
    {
        /* EN: Element buffer bindings belong to the currently selected VAO.
         * RU: Привязка индексов относится к текущему VAO, в том числе у скелета. */
        gl->glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, cache.edges);
        return gl->glGetError() == GL_NO_ERROR;
    }
    if (!cache.edges)
    {
        gl->glGenBuffers(1, &cache.edges);
    }
    if (!cache.edges)
    {
        return false;
    }
    uint32_t *indices = static_cast<uint32_t *>(std::malloc(count * 2U * sizeof(uint32_t)));
    if (!indices)
    {
        return false;
    }
    for (size_t i = 0; i < count; i += 3)
    {
        indices[2*i] = static_cast<uint32_t>(i);
        indices[2*i+1] = static_cast<uint32_t>(i+1);
        indices[2*i+2] = static_cast<uint32_t>(i+1);
        indices[2*i+3] = static_cast<uint32_t>(i+2);
        indices[2*i+4] = static_cast<uint32_t>(i+2);
        indices[2*i+5] = static_cast<uint32_t>(i);
    }
    gl->glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, cache.edges);
    gl->glBufferData(GL_ELEMENT_ARRAY_BUFFER, count*2U*sizeof(uint32_t), indices, GL_STATIC_DRAW);
    std::free(indices);
    if (gl->glGetError() != GL_NO_ERROR)
    {
        return false;
    }
    cache.edge_corners = count;
    return true;
}


/* EN: Wire passes display hidden edges and need only color. Allocate D24
 * on the first filled draw. Reuse it across mode changes at this size,
 * but drop stale depth storage when a wire-only resize changes the target.
 * RU: Каркас показывает невидимые рёбра, нужен только цвет. Создать D24
 * при первой заливке и повторно использовать при смене режима. При смене
 * размера в режиме каркаса освободить прежнюю текстуру глубины. */
bool target(const FvmGl *gl, FvmGlesPreview &cache, unsigned int width, unsigned int height, bool wire)
{
    if (!cache.framebuffer)
    {
        gl->glGenFramebuffers(1, &cache.framebuffer);
        gl->glGenTextures(1, &cache.color);
    }
    if (!cache.framebuffer || !cache.color)
    {
        return false;
    }
    gl->glBindFramebuffer(GL_FRAMEBUFFER, cache.framebuffer);
    const bool resize = cache.width != width || cache.height != height;
    if (!resize && (wire || cache.depth))
    {
        return true;
    }
    gl->glActiveTexture(GL_TEXTURE0);
    if (resize)
    {
        gl->glBindTexture(GL_TEXTURE_2D, cache.color);
        gl->glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, 0);
        gl->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        gl->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        gl->glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, cache.color, 0);
    }
    if (wire && cache.depth)
    {
        gl->glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, 0, 0);
        gl->glDeleteTextures(1, &cache.depth);
        cache.depth = 0;
    }
    if (!wire)
    {
        if (!cache.depth)
        {
            gl->glGenTextures(1, &cache.depth);
            if (!cache.depth)
            {
                return false;
            }
        }
        gl->glBindTexture(GL_TEXTURE_2D, cache.depth);
        gl->glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24, width, height, 0,
            GL_DEPTH_COMPONENT, GL_UNSIGNED_INT, 0);
        gl->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        gl->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        gl->glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, cache.depth, 0);
    }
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
        if (cache.skin_program)
        {
            gl->glDeleteProgram(cache.skin_program);
        }
        gl->glDeleteVertexArrays(1,&cache.skin_array);
        gl->glDeleteBuffers(1,&cache.skin_buffer);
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
    const FvmPreviewRect *region, uint64_t revision, GLuint borrowed, const FvmBitmapSkin *skin)
{
    const FvmPreviewRect full = {0,0,width,height};
    const FvmPreviewRect &read = region ? *region : full;
    if ((borrowed && pixels) || (!pixels && region) || !vertices || !width || !height || read.left > read.right || read.top > read.bottom ||
        read.right > width || read.bottom > height)
    {
        return false;
    }
    if (!count || count > FVM_PREVIEW_FACES*3U || count % 3U ||
        count > static_cast<size_t>(-1)/2U/sizeof(SkinVertexData))
    {
        return false;
    }
    /* EN: Proven empty admission needs neither GPU storage nor a draw.
     * Preserve the retained cache for the next visible frame.
     * RU: Доказанно пустая область не требует памяти и вывода GPU.
     * Сохраняем кеш для следующего видимого кадра. */
    if (read.left == read.right || read.top == read.bottom)
    {
        fvm_gles_preview_background(width, height, transparent, pixels);
        cache.readback_pixels = 0;
        cache.cpu_flip_rows = 0;
        return true;
    }
    const bool ready = skin ?
        skin_program(gl,cache) && skin_geometry(gl,cache,*skin,count) :
        program(gl,cache) && geometry(gl,cache,vertices,count,revision);
    if (!ready ||
        (wire && !edges(gl, cache, count)) || !target(gl, cache, width, height, wire))
    {
        return false;
    }
    if (borrowed)
    {
        gl->glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, borrowed, 0);
        if (gl->glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE ||
            gl->glGetError() != GL_NO_ERROR)
        {
            gl->glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, cache.color, 0);
            return false;
        }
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
    if (wire)
    {
        gl->glDisable(GL_DEPTH_TEST);
    }
    else
    {
        gl->glEnable(GL_DEPTH_TEST);
        gl->glDepthFunc(GL_LEQUAL);
        gl->glDepthMask(GL_TRUE);
    }
    gl->glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    gl->glViewport(0, 0, width, height);
    gl->glClearColor(0, 0, 0, transparent ? 0.0f : 1.0f);
    gl->glClear(wire ? GL_COLOR_BUFFER_BIT : GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    gl->glUseProgram(skin ? cache.skin_program : cache.program);
    const float viewport[4] = {8.0f * camera.size / width, 8.0f * camera.size / height,
        2.0f * camera.x / width - 1.0f, 1.0f - 2.0f * camera.y / height};
    gl->glUniform4fv(skin ? cache.skin_rows : cache.rows_uniform, 3, camera.rows[0]);
    gl->glUniform4fv(skin ? cache.skin_viewport : cache.viewport_uniform, 1, viewport);
    if (skin)
    {
        skin_uniforms(gl,cache,*skin);
    }
    gl->glUniform1i(skin ? cache.skin_wire : cache.wire_uniform, wire ? 1 : 0);
    if (wire)
    {
        /* EN: Show every edge, including behind other faces.
         * RU: Показать все рёбра, в том числе за другими гранями. */
        gl->glDrawElements(GL_LINES, static_cast<GLsizei>(count*2U), GL_UNSIGNED_INT, 0);
    }
    else
    {
        gl->glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(count));
    }
    if (clipped)
    {
        gl->glDisable(GL_SCISSOR_TEST);
    }
    if (!wire && gl->invalidate)
    {
        /* EN: Only color leaves this private FBO. Discard D24 before
         * readback or a shared texture fence so tiled GPUs can skip its store.
         * RU: Из FBO выдаётся только цвет. Отбросить D24 до чтения или
         * барьера общей текстуры, чтобы тайловый GPU мог пропустить запись. */
        const GLenum unused = GL_DEPTH_ATTACHMENT;
        gl->invalidate(GL_FRAMEBUFFER,1,&unused);
    }
    if (borrowed)
    {
        gl->glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, cache.color, 0);
    }
    if (!pixels)
    {
        /* EN: A shared colour target has a full clear and requires no CPU
         * transfer. The host samples it after a cross-context fence.
         * RU: У общей цели полный фон без копирования в CPU. Хост читает
         * её текстуру после межконтекстного барьера. */
        cache.readback_pixels = 0;
        cache.cpu_flip_rows = 0;
        return gl->glGetError() == GL_NO_ERROR;
    }
    if (!fvm_gles_preview_readback(gl, width, height, transparent, read, pixels, cache.cpu_flip_rows))
    {
        return false;
    }
    cache.readback_pixels = static_cast<size_t>(read.right-read.left)*(read.bottom-read.top);
    return true;
}
