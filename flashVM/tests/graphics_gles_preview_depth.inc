/* Copyright (c) 2027 bhgv
 * EN: Trace private FBO operations while drawing into a real EGL context.
 * RU: Считать операции приватного FBO при выводе в настоящем контексте EGL.
 */

const FvmGl *driver = 0; /* Borrowed during depth_cases / Заимствован на время depth_cases. */
unsigned depth_clears = 0; /* Actual D24 clears / Число очисток D24. */
unsigned color_clears = 0; /* Actual RGBA clears / Число очисток RGBA. */
unsigned depth_discards = 0; /* Valid D24 hints / Правильные сбросы D24. */
unsigned edge_uploads = 0; /* Wire buffer writes / Записи индексов каркаса. */


/* EN: Count clears by attachment. RU: Посчитать очистки отдельных буферов. */
void GL_APIENTRY trace_clear(GLbitfield mask)
{
    color_clears += (mask & GL_COLOR_BUFFER_BIT) != 0;
    depth_clears += (mask & GL_DEPTH_BUFFER_BIT) != 0;
    driver->glClear(mask);
}


/* EN: Never accept an instruction to discard the visible color.
 * RU: Не допустить сброса видимой текстуры цвета. */
void GL_APIENTRY trace_discard(GLenum target, GLsizei count, const GLenum *names)
{
    if (target != GL_FRAMEBUFFER || count != 1 || !names || *names != GL_DEPTH_ATTACHMENT)
    {
        depth_discards = 100;
        return;
    }
    ++depth_discards;
    if (driver->invalidate)
    {
        driver->invalidate(target,count,names);
    }
}


/* EN: Count edge data transfers, including reuploads of the same name.
 * RU: Считать загрузки рёбер, включая повторные с тем же именем. */
void GL_APIENTRY trace_data(GLenum target, GLsizeiptr size, const void *data, GLenum usage)
{
    edge_uploads += target == GL_ELEMENT_ARRAY_BUFFER;
    driver->glBufferData(target,size,data,usage);
}


/* EN: Verify lazy depth, wire index prefixes, resize, a driver without the
 * hint and texture-only frames. Pixels must agree with normal depth testing.
 * RU: Проверить отложенную глубину, префиксы индексов, смену размера,
 * отсутствие функции сброса и кадры без чтения. Сверить пиксели с D24. */
bool depth_cases(const FvmGl *gl)
{
    FvmGl trace = *gl;
    driver = gl;
    trace.glClear = trace_clear;
    trace.glBufferData = trace_data;
    trace.invalidate = trace_discard;
    FvmGlesPreview cache = {};
    unsigned char pixels[Edge*Edge*4U];
    const FvmPreviewCamera camera = {{{1,0,0,0},{0,1,0,0},{0,0,1,0}},8,16,16};
    bool ok = fvm_gles_preview_draw(&trace,cache,Model,6,camera,Edge,Edge,true,pixels,true) &&
        wire_pixels(pixels) && !cache.depth && !depth_clears && !depth_discards && edge_uploads == 1;
    const GLuint color = cache.color;
    ok = ok && fvm_gles_preview_draw(&trace,cache,Model,6,camera,Edge,Edge,true,pixels) &&
        cache.depth && cache.color == color && green(pixels,16,16) && depth_clears == 1 && depth_discards == 1;
    const GLuint depth = cache.depth;
    ok = ok && fvm_gles_preview_draw(&trace,cache,Model,3,camera,Edge,Edge,true,pixels,true) &&
        depth == cache.depth && depth_clears == 1 && edge_uploads == 1 &&
        fvm_gles_preview_draw(&trace,cache,Model,6,camera,Edge,Edge/2,true,pixels,true) &&
        !cache.depth && depth_discards == 1 && edge_uploads == 1 &&
        fvm_gles_preview_draw(&trace,cache,Model,6,camera,Edge,Edge/2,true,0) &&
        cache.depth && depth_discards == 2 && !cache.readback_pixels;
    trace.invalidate = 0;
    ok = ok && fvm_gles_preview_draw(&trace,cache,Model,6,camera,Edge,Edge,true,pixels) &&
        green(pixels,16,16) && depth_discards == 2 && depth_clears == 3 && color_clears == 6;
    std::printf("Preview clears color=%u depth=%u discard=%u edge uploads=%u\n",
        color_clears,depth_clears,depth_discards,edge_uploads);
    fvm_gles_preview_release(gl,cache);
    driver = 0;
    return ok;
}
