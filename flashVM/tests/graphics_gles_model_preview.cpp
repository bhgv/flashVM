/* Copyright (c) 2026 bhgv
 * EN: Check retained GLES model buffer/target reuse and exact color/depth behavior.
 * RU: Проверить переиспользование буфера/цели модели GLES, цвет и глубину.
 */
#include "../src/capi/gles/preview.hpp"
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace
{
/* EN: Two overlapping faces; the green face is closer.
 * RU: Две перекрывающиеся грани; зелёная ближе. */
const FvmPreviewVertex Model[] = {
    {{-1,-1,0},{0,0,1},{255,0,0}}, {{1,-1,0},{0,0,1},{255,0,0}}, {{0,1,0},{0,0,1},{255,0,0}},
    {{-1,-1,1},{0,0,1},{0,255,0}}, {{1,-1,1},{0,0,1},{0,255,0}}, {{0,1,1},{0,0,1},{0,255,0}}
};
const unsigned int Edge = 32; /* Test target edge in pixels / Размер цели. */


/* EN: Read a top-down pixel and check opaque green to within one shade level.
 * RU: Проверить непрозрачный зелёный пиксель с точностью в один уровень. */
bool green(const unsigned char *pixels, unsigned int x, unsigned int y)
{
    const unsigned char *pixel = pixels+(y*Edge+x)*4U;
    return pixel[0] == 0 && pixel[1] >= 223 && pixel[1] <= 225 && pixel[2] == 0 && pixel[3] == 255;
}


/* EN: Verify that only cyan one-pixel lines cover the image, including a
 * rear edge crossing the nearer face. Half-pixel rounding varies by driver.
 * RU: Проверить только голубые линии, включая заднее ребро внутри ближней
 * грани. Округление на полпикселя может различаться между драйверами. */
bool wire_pixels(const unsigned char *pixels)
{
    unsigned int covered = 0;
    for (unsigned int i = 0; i < Edge*Edge; ++i)
    {
        const unsigned char *pixel = pixels+i*4U;
        if (pixel[3])
        {
            if (pixel[0] != 123 || pixel[1] != 230 || pixel[2] != 237 || pixel[3] != 255)
            {
                return false;
            }
            ++covered;
        }
    }
    const bool rear = pixels[(23*Edge+16)*4U+3] || pixels[(24*Edge+16)*4U+3];
    return covered > 70 && covered < 160 && rear && !pixels[(16*Edge+16)*4U+3];
}


/* EN: Move the camera alone, then change geometry, then recreate the target.
 * RU: Сменить только камеру, затем геометрию, затем пересоздать цель. */
bool exercise(const FvmGl *gl, FvmGlesPreview &cache)
{
    unsigned char pixels[Edge*Edge*4U];
    FvmPreviewCamera camera = {{{1,0,0,0},{0,1,0,0},{0,0,1,0}},8,16,16};
    if (!fvm_gles_preview_draw(gl, cache, Model, 6, camera, Edge, Edge, true, pixels) ||
        !green(pixels, 16, 16) || pixels[3])
    {
        return false;
    }
    const FvmPreviewVertex *shadow = cache.shadow;
    const GLuint vbo = cache.buffer;
    const GLuint target = cache.framebuffer;
    const GLuint color = cache.color;
    const GLuint depth = cache.depth;
    const GLuint program = cache.program;
    if (cache.edges ||
        !fvm_gles_preview_draw(gl, cache, Model, 6, camera, Edge, Edge, true, pixels, true) ||
        !wire_pixels(pixels) || !cache.edges || cache.edge_corners != 6 || cache.shadow != shadow)
    {
        return false;
    }
    const GLuint ebo = cache.edges;
    camera.x = 24;
    if (!fvm_gles_preview_draw(gl, cache, Model, 6, camera, Edge, Edge, true, pixels, true) ||
        cache.edges != ebo || cache.edge_corners != 6 || cache.shadow != shadow ||
        pixels[(16*Edge+24)*4U+3])
    {
        return false;
    }
    if (!fvm_gles_preview_draw(gl, cache, Model, 6, camera, Edge, Edge, true, pixels) ||
        !green(pixels, 24, 16) || pixels[(16*Edge+8)*4U+3] ||
        cache.shadow != shadow || cache.buffer != vbo || cache.framebuffer != target ||
        cache.color != color || cache.depth != depth || cache.program != program)
    {
        return false;
    }
    FvmPreviewVertex changed[6];
    std::memcpy(changed, Model, sizeof(Model));
    for (unsigned int i = 3; i < 6; ++i)
    {
        changed[i].color[1] = 0;
        changed[i].color[2] = 255;
    }
    if (!fvm_gles_preview_draw(gl, cache, changed, 6, camera, Edge, Edge, false, pixels))
    {
        return false;
    }
    const unsigned char *pixel = pixels+(16*Edge+24)*4U;
    if (pixel[0] || pixel[1] || pixel[2] < 223 || pixel[3] != 255 || pixels[3] != 255 ||
        cache.buffer != vbo || std::memcmp(cache.shadow, changed, sizeof(changed)))
    {
        return false;
    }
    if (!fvm_gles_preview_draw(gl, cache, changed, 6, camera, Edge, Edge, true, pixels, true) ||
        cache.edges != ebo || cache.edge_corners != 6 ||
        !fvm_gles_preview_draw(gl, cache, changed, 3, camera, Edge, Edge, true, pixels, true) ||
        cache.edges != ebo || cache.edge_corners != 3 ||
        !fvm_gles_preview_draw(gl, cache, changed, 6, camera, Edge, Edge, true, pixels, true) ||
        cache.edges != ebo || cache.edge_corners != 6)
    {
        return false;
    }
    return fvm_gles_preview_draw(gl, cache, changed, 6, camera, Edge, Edge/2U, true, pixels) &&
        cache.width == Edge && cache.height == Edge/2U;
}
}


/* EN: Run on the same EGL probe as Stage3D; skip explicitly without a suitable driver.
 * RU: Использовать проверку EGL Stage3D; явно пропустить без подходящего драйвера. */
int main()
{
    char message[128];
    FvmEgl *owner = fvm_egl_open(message, sizeof(message), true);
    if (!owner || !fvm_egl_enter(owner))
    {
        fvm_egl_close(owner);
        std::printf("SKIP preview EGL: %s\n", message);
        return 77;
    }
    const FvmGl *gl = fvm_egl_gl(owner);
    FvmGlesPreview cache = {};
    const bool success = exercise(gl, cache);
    std::printf("Retained model cache on %s: %s\n", fvm_egl_renderer(owner), success ? "PASS" : "FAIL");
    fvm_gles_preview_release(gl, cache);
    fvm_egl_leave(owner);
    fvm_egl_close(owner);
    return success ? EXIT_SUCCESS : EXIT_FAILURE;
}
