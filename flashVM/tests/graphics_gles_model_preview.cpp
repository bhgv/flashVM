/* Copyright (c) 2026 bhgv
 * EN: Check retained GLES model buffer/target reuse and exact color/depth behavior.
 * RU: Проверить переиспользование буфера/цели модели GLES, цвет и глубину.
 */
#include "../src/capi/gles/preview.hpp"
#include "../src/standard/bitmap_skin.hpp"
#include "../src/capi/preview_bounds.hpp"
#include "../src/capi/preview_skin_bounds.hpp"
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

#include "graphics_gles_model_skin.inc"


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


/* EN: Compare the actual preflight rectangle to a full GPU transfer with
 * identical draw state. Include clipped, rotated, near-plane and empty cases.
 * RU: Сверить настоящую область допуска с полным чтением GPU при том же
 * состоянии. Проверить отсечение, повороты, ближнюю плоскость и пустой кадр. */
bool readback_cases(const FvmGl *gl, FvmGlesPreview &cache)
{
    unsigned char whole[Edge*Edge*4U], partial[Edge*Edge*4U], fallback[Edge*Edge*4U];
    FvmGl portable = *gl;
    portable.reverse_pack = 0;
    size_t driver_rows = 0, cpu_pairs = 0;
    const unsigned int Scales[] = {4,8,16,128,1024}; /* Projection sizes / Масштабы. */
    size_t transferred = 0;
    unsigned int empty = 0;
    for (unsigned int i = 0; i < 25; ++i)
    {
        const double yaw = i*0.3490658504;
        const double pitch = i*-0.1919862177;
        const float cy = static_cast<float>(std::cos(yaw)), sy = static_cast<float>(std::sin(yaw));
        const float cp = static_cast<float>(std::cos(pitch)), sp = static_cast<float>(std::sin(pitch));
        FvmPreviewCamera camera = {{{cy,0,sy,0},{sy*sp,cp,-cy*sp,0},{-sy*cp,sp,cy*cp,0}},
            static_cast<float>(Scales[i%5]), static_cast<float>(16+static_cast<int>(i%7)*7-14),
            static_cast<float>(16-static_cast<int>(i%9)*6+24)};
        if (i == 0)
        {
            camera.x = camera.y = 16;
        }
        else if (i == 24)
        {
            camera.x = -4096;
        }
        FvmPreviewVertex model[6];
        std::memcpy(model, Model, sizeof(Model));
        if (i % 3 == 1)
        {
            model[5].position[0] = 0;
            model[5].position[1] = 0;
            model[5].position[2] = 3;
        }
        for (unsigned int mode = 0; mode < 4; ++mode)
        {
            const bool wire = (mode & 1U) != 0;
            const bool transparent = (mode & 2U) != 0;
            FvmPreviewRect region = {0,0,0,0};
            const unsigned long bound = fvm_preview::samples(camera, model, 6, Edge, Edge, wire, region);
            const size_t area = static_cast<size_t>(region.right-region.left)*(region.bottom-region.top);
            if (bound > FVM_GRAPHICS_DRAW_MAX_SAMPLES ||
                !fvm_gles_preview_draw(&portable, cache, model, 6, camera, Edge, Edge, transparent, whole, wire) ||
                cache.readback_pixels != Edge*Edge || cache.cpu_flip_rows != Edge/2U ||
                !fvm_gles_preview_draw(gl, cache, model, 6, camera, Edge, Edge, transparent, partial, wire, &region) ||
                cache.readback_pixels != area || std::memcmp(whole, partial, sizeof(whole)))
            {
                std::fprintf(stderr, "Readback mismatch case %u mode %u region %u,%u..%u,%u\n",
                    i, mode, region.left, region.top, region.right, region.bottom);
                return false;
            }
            driver_rows += cache.cpu_flip_rows;
            if (!fvm_gles_preview_draw(&portable, cache, model, 6, camera, Edge, Edge, transparent,
                    fallback, wire, &region) ||
                cache.cpu_flip_rows != (area ? (region.bottom-region.top)/2U : 0U) ||
                std::memcmp(whole, fallback, sizeof(whole)))
            {
                return false;
            }
            cpu_pairs += cache.cpu_flip_rows;
            if (!area)
            {
                ++empty;
            }
            transferred += area;
        }
    }
    GLint row = -1;
    gl->glGetIntegerv(GL_PACK_ROW_LENGTH, &row);
    std::printf("Readback %lu / %u pixels, %u empty transfers\n",
        static_cast<unsigned long>(transferred), 100U*Edge*Edge, empty);
    GLint pack = 0;
    if (gl->reverse_pack)
    {
        gl->glGetIntegerv(gl->reverse_pack, &pack);
    }
    std::printf("Reverse packing token 0x%x: %lu row pairs swapped (portable %lu)\n",
        static_cast<unsigned int>(gl->reverse_pack), static_cast<unsigned long>(driver_rows),
        static_cast<unsigned long>(cpu_pairs));
    return row == 0 && pack == 0 && gl->glGetError() == GL_NO_ERROR && empty &&
        transferred < 100U*Edge*Edge && cpu_pairs &&
        (gl->reverse_pack ? driver_rows == 0 : driver_rows == cpu_pairs);
}


/* EN: Exercise spans wider than the CPU swap block, odd row counts, a
 * padded destination and a rectangle with background on every side.
 * RU: Проверить широкие строки, нечётное число строк, шаг строки и фон
 * со всех сторон ограниченной области. */
bool wide_readback(const FvmGl *gl, FvmGlesPreview &cache)
{
    const unsigned int Width = 257U, Height = 97U, Bytes = Width*Height*4U;
    unsigned char full[Bytes+8U], partial[Bytes+8U];
    const FvmPreviewCamera camera = {{{1,0,0,0},{0,1,0,0},{0,0,1,0}}, 28, 130, 48};
    const FvmPreviewRect region = {30,7,231,90};
    FvmGl portable = *gl;
    portable.reverse_pack = 0;
    for (unsigned int mode = 0; mode < 2; ++mode)
    {
        std::memset(full, 0x5a, sizeof(full));
        std::memset(partial, 0xa5, sizeof(partial));
        const bool transparent = mode != 0;
        if (!fvm_gles_preview_draw(&portable, cache, Model, 6, camera, Width, Height,
                transparent, full+4) ||
            !fvm_gles_preview_draw(&portable, cache, Model, 6, camera, Width, Height,
                transparent, partial+4, false, &region) ||
            cache.cpu_flip_rows != (region.bottom-region.top)/2U ||
            std::memcmp(full+4, partial+4, Bytes))
        {
            return false;
        }
        for (unsigned int i = 0; i < 4; ++i)
        {
            if (partial[i] != 0xa5 || partial[Bytes+4U+i] != 0xa5)
            {
                return false;
            }
        }
        if (!fvm_gles_preview_draw(gl, cache, Model, 6, camera, Width, Height,
                transparent, partial+4, false, &region) ||
            std::memcmp(full+4, partial+4, Bytes))
        {
            return false;
        }
    }
    return true;
}


/* EN: Empty admissions must not create or replace retained GL resources.
 * RU: Пустая область не создаёт и не изменяет ресурсы GL. */
bool empty_frames(const FvmGl *gl)
{
    FvmGlesPreview cache = {};
    unsigned char pixels[Edge*Edge*4U];
    const FvmPreviewCamera camera = {{{1,0,0,0},{0,1,0,0},{0,0,1,0}}, 8, 16, 16};
    const FvmPreviewRect empty = {0,0,0,0};
    for (unsigned int pass = 0; pass < 2; ++pass)
    {
        std::memset(pixels, 127, sizeof(pixels));
        const bool transparent = pass == 0;
        if (!fvm_gles_preview_draw(gl, cache, Model, 6, camera, Edge, Edge, transparent,
                pixels, true, &empty, 1) ||
            cache.program || cache.array || cache.buffer || cache.edges || cache.framebuffer ||
            cache.color || cache.depth || cache.geometry_uploads || cache.readback_pixels)
        {
            return false;
        }
        for (size_t i = 0; i < sizeof(pixels); ++i)
        {
            if (pixels[i] != (!transparent && i%4U == 3U ? 255 : 0))
            {
                return false;
            }
        }
    }
    bool ok = fvm_gles_preview_draw(gl, cache, Model, 6, camera, Edge, Edge, true, pixels, false, 0, 1);
    FvmGlesPreview prior;
    std::memcpy(&prior, &cache, sizeof(prior));
    ok = ok && fvm_gles_preview_draw(gl, cache, Model, 3, camera, Edge/2U, Edge, true, pixels,
        true, &empty, 2) && !cache.readback_pixels;
    prior.readback_pixels = 0;
    prior.cpu_flip_rows = 0;
    ok = ok && !std::memcmp(&cache, &prior, sizeof(cache)) &&
        fvm_gles_preview_draw(gl, cache, Model, 6, camera, Edge, Edge, true, pixels, false, 0, 1) &&
        cache.geometry_uploads == 1;
    fvm_gles_preview_release(gl, cache);
    return ok;
}


/* EN: A shared point fan must preserve both the budget and clipped region,
 * even at the limit. Test without a GPU, including distinct face attributes.
 * RU: Общие точки сохраняют бюджет и область, включая превышение предела,
 * без GPU и при разных атрибутах грани. */
bool indexed_bounds()
{
    const unsigned int Faces = 64, Points = Faces+1, Corners = Faces*3;
    FvmPreviewVertex mesh[Corners];
    FvmPreviewProjected scratch[Points];
    uint32_t corner_points[Corners], first_corners[Points];
    for (unsigned int i = 0; i < Corners; ++i)
    {
        const unsigned int face = i/3, corner = i%3;
        const unsigned int point = corner == 0 ? 0 : (face+corner-1)%Faces+1;
        corner_points[i] = static_cast<uint32_t>(point);
        if (!i || (corner == 1 && face == 0) || (corner == 2 && face+1 < Faces))
        {
            first_corners[point] = static_cast<uint32_t>(i);
        }
        const float angle = static_cast<float>(point)*6.28318530718f/Faces;
        FvmPreviewVertex value = {{0,0,0},{0,0,1},{255,0,0}};
        value.position[0] = point ? std::cos(angle) : 0;
        value.position[1] = point ? std::sin(angle) : 0;
        value.position[2] = point ? 0.4f*std::cos(angle*3) : 0;
        value.color[0] = static_cast<unsigned char>(face);
        mesh[i] = value;
    }
    unsigned int empty = 0, rejected = 0;
    for (unsigned int i = 0; i < 32; ++i)
    {
        const float cy = static_cast<float>(std::cos(i*0.23)), sy = static_cast<float>(std::sin(i*0.23));
        const float scale = i == 30 ? 4096.0f : 20.0f + i*5;
        FvmPreviewCamera camera = {{{cy,0,sy,0},{0,1,0,0},{-sy,0,cy,0}},scale,32,32};
        const unsigned int edge = i == 30 ? 8192 : 64;
        if (i == 30)
        {
            camera.x = camera.y = 4096;
        }
        if (i == 31)
        {
            camera.x = -4096;
        }
        for (unsigned int wire = 0; wire < 2; ++wire)
        {
            FvmPreviewRect a, b;
            const unsigned long old_bound = fvm_preview::samples(camera, mesh, Corners, edge, edge, wire != 0, a);
            const unsigned long new_bound = fvm_preview::samples_indexed(camera, mesh, Corners,
                corner_points, first_corners, Points, scratch, edge, edge, wire != 0, b);
            if (old_bound != new_bound || a.left != b.left || a.top != b.top ||
                a.right != b.right || a.bottom != b.bottom)
            {
                std::fprintf(stderr, "Indexed admission mismatch camera %u wire %u\n", i, wire);
                return false;
            }
            if (!old_bound)
            {
                ++empty;
            }
            if (old_bound > FVM_GRAPHICS_DRAW_MAX_SAMPLES)
            {
                ++rejected;
            }
        }
    }
    std::printf("Indexed admission: %u corners -> %u projections, %u empty, %u rejected\n",
        Corners, Points, empty, rejected);
    return empty >= 2 && rejected > 0;
}


#include "graphics_gles_preview_depth.inc"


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
        cache.edges != ebo || cache.edge_corners != 6 ||
        !fvm_gles_preview_draw(gl, cache, changed, 6, camera, Edge, Edge, true, pixels, true) ||
        cache.edges != ebo || cache.edge_corners != 6)
    {
        return false;
    }
    return fvm_gles_preview_draw(gl, cache, changed, 6, camera, Edge, Edge/2U, true, pixels) &&
        cache.width == Edge && cache.height == Edge/2U;
}
/* EN: Immutable tickets skip geometry copies/uploads across draws and clones.
 * RU: Номера неизменных моделей исключают копии и загрузки между кадрами и клонами. */
bool revisions(const FvmGl *gl, FvmGlesPreview &cache)
{
    fvm_gles_preview_release(gl, cache);
    unsigned char pixels[Edge*Edge*4U];
    FvmPreviewCamera camera = {{{1,0,0,0},{0,1,0,0},{0,0,1,0}},8,16,16};
    FvmPreviewVertex clone[6];
    std::memcpy(clone, Model, sizeof(Model));
    if (!fvm_gles_preview_draw(gl, cache, Model, 6, camera, Edge, Edge, true, pixels, false, 0, 1) ||
        !green(pixels, 16, 16) || cache.shadow || cache.revision != 1 || cache.geometry_uploads != 1)
    {
        return false;
    }
    camera.x = 24;
    if (!fvm_gles_preview_draw(gl, cache, clone, 6, camera, Edge, Edge, true, pixels, true, 0, 1) ||
        !fvm_gles_preview_draw(gl, cache, clone, 6, camera, Edge, Edge, true, pixels, false, 0, 1) ||
        !green(pixels, 24, 16) || cache.shadow || cache.geometry_uploads != 1)
    {
        return false;
    }
    for (unsigned int i = 3; i < 6; ++i)
    {
        clone[i].color[1] = 0;
        clone[i].color[2] = 255;
    }
    if (!fvm_gles_preview_draw(gl, cache, clone, 6, camera, Edge, Edge, true, pixels, false, 0, 2) ||
        cache.shadow || cache.revision != 2 || cache.geometry_uploads != 2)
    {
        return false;
    }
    const unsigned char *pixel = pixels+(16*Edge+24)*4U;
    if (pixel[0] || pixel[1] || pixel[2] < 223 || pixel[3] != 255 ||
        !fvm_gles_preview_draw(gl, cache, Model, 6, camera, Edge, Edge, true, pixels, false, 0, 1) ||
        !green(pixels, 24, 16) || cache.geometry_uploads != 3 ||
        !fvm_gles_preview_draw(gl, cache, Model, 6, camera, Edge, Edge, true, pixels) ||
        !cache.shadow || cache.revision || cache.geometry_uploads != 4 ||
        !fvm_gles_preview_draw(gl, cache, Model, 6, camera, Edge, Edge, true, pixels) ||
        cache.geometry_uploads != 4 ||
        !fvm_gles_preview_draw(gl, cache, clone, 6, camera, Edge, Edge, true, pixels) ||
        cache.geometry_uploads != 5 || std::memcmp(cache.shadow, clone, sizeof(clone)) ||
        !fvm_gles_preview_draw(gl, cache, Model, 6, camera, Edge, Edge, true, pixels, false, 0, 1) ||
        cache.shadow || cache.geometry_uploads != 6 || !green(pixels, 24, 16))
    {
        return false;
    }
    fvm_gles_preview_release(gl, cache);
    return fvm_gles_preview_draw(gl, cache, Model, 6, camera, Edge, Edge, true, pixels, false, 0, 1) &&
        !cache.shadow && cache.geometry_uploads == 1 && green(pixels, 24, 16);
}

}


/* EN: Run on the same EGL probe as Stage3D; skip explicitly without a suitable driver.
 * RU: Использовать проверку EGL Stage3D; явно пропустить без подходящего драйвера. */
int main()
{
    if (!indexed_bounds())
    {
        return EXIT_FAILURE;
    }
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
    const bool success = depth_cases(gl) && exercise(gl, cache) && readback_cases(gl, cache) && wide_readback(gl, cache) && empty_frames(gl) &&
        revisions(gl, cache) && weighted_grid(gl, cache);
    std::printf("Retained model cache on %s: %s\n", fvm_egl_renderer(owner), success ? "PASS" : "FAIL");
    fvm_gles_preview_release(gl, cache);
    fvm_egl_leave(owner);
    fvm_egl_close(owner);
    return success ? EXIT_SUCCESS : EXIT_FAILURE;
}
