/* Copyright (c) 2027 bhgv
 * [GC:] EN: Use a real EGL host to consume the shared model texture and
 * check isolation, repeated submissions, stale pixels and owner rejection.
 * RU: Настоящий хост EGL проверяет общую текстуру, изоляцию, повторный
 * вывод, старые пиксели и отказ при смене владельца.
 */
#include "../ports/gles/egl_runtime.hpp"
#include "../src/capi/model_texture_host.h"
#include "../src/capi/preview_admission.hpp"
#include "../src/standard/bitmap_state.hpp"
#include "../src/core/object_root_scope.hpp"
#include "flashvm/model_texture.h"
#include "flashvm/standard.h"
#include <algorithm>
#include <cstdio>
#include <cstring>

#define CHECK(test) do { if (!(test)) { std::fprintf(stderr, "texture:%d: %s\n", __LINE__, #test); return false; } } while (0)

namespace
{
const unsigned int Edge = 64; /* Fixture width and height / Размер теста. */
const FvmPreviewVertex Model[] = {
    {{-1,-1,0},{0,0,1},{255,0,0}}, {{1,-1,0},{0,0,1},{255,0,0}}, {{0,1,0},{0,0,1},{255,0,0}}
}; /* One front-facing triangle / Один треугольник. */


/* EN: Attach the returned texture in the host, read only in this test
 * oracle and verify a red sample or transparent background.
 * RU: Привязать текстуру у хоста. Читать только в тестовом оракуле,
 * проверить красный пиксель либо прозрачный фон. */
bool sample(const FvmGl *gl, GLuint texture, unsigned int x, unsigned int y, bool filled)
{
    gl->glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, texture, 0);
    CHECK(gl->glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE);
    unsigned char rgba[4] = {0,0,0,0};
    gl->glReadPixels(x, Edge-1U-y, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, rgba);
    CHECK(gl->glGetError() == GL_NO_ERROR && rgba[1] == 0 && rgba[2] == 0);
    CHECK(filled ? rgba[0] >= 223 && rgba[0] <= 225 && rgba[3] == 255 : !rgba[0] && !rgba[3]);
    return true;
}


/* [GC:] EN: With host current, alternate between two positions, then
 * test wire, offscreen, invalid and wrong-context draws on the same renderer.
 * RU: При текущем host чередовать две позиции, проверить каркас, вывод за
 * экран, некорректные данные и другой контекст на том же рендерере. */
bool check(FvmEgl *host, FVM_Context *context)
{
    const FvmGl *gl = fvm_egl_gl(host);
    GLuint framebuffer = 0;
    gl->glGenFramebuffers(1, &framebuffer);
    gl->glBindFramebuffer(GL_FRAMEBUFFER, framebuffer);
    gl->glViewport(2, 4, 17, 19);
    FVM_ModelTexture *renderer = 0;
    CHECK(fvm_model_texture_open(0) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_model_texture_open(&renderer) == FVM_OK && renderer);
    CHECK(fvm_standard_install(context) == FVM_OK);
    FVM_Value image;
    CHECK(fvm_bitmap_create_solid(context, Edge, Edge, true, 0xff123456UL, &image) == FVM_OK);
    FVM_ObjectRootScope root(context, image.object);
    FVM_BitmapState *state = fvm_bitmap_pixels(image.object);
    CHECK(state);
    unsigned int texture = 0;
    double camera[] = {0,0,12,16,24};
    CHECK(fvm_model_texture_draw(renderer, context, image.object, camera, 0, &texture) == FVM_NOT_FOUND);
    for (size_t i = 0; i < 3; ++i)
    {
        state->preview_vertices.push_back(Model[i]);
    }
    /* EN: Confirm a second projection is skipped only for the exact
     * submission. Poison scratch, never the source vertices or the camera.
     * RU: Убедиться, что повторная проекция пропускается лишь для того же
     * вывода. Менять только рабочий буфер, сохраняя исходные точки и камеру. */
    for (unsigned i = 0; i < 3; ++i)
    {
        state->preview_corner_points.push_back(i);
        state->preview_first_corners.push_back(i);
    }
    state->preview_projection.resize(3);
    FvmPreviewCamera prepared;
    FvmPreviewRect region;
    CHECK(fvm_preview::make_camera(camera, prepared));
    CHECK(fvm_preview::mesh_samples(*state, prepared, false, region) <= FVM_GRAPHICS_DRAW_MAX_SAMPLES);
    std::copy(camera, camera + 5, state->preview_pose);
    state->preview_layer = 1;
    state->preview_revision = state->preview_admission = 1;
    double &projected = state->preview_projection[0].values[0];
    const double marker = -123456;
    projected = marker;
    CHECK(fvm_preview::admit_direct(*state, camera, prepared, false) == fvm_preview::DirectReady);
    CHECK(projected == marker);
    CHECK(fvm_model_texture_draw(renderer, context, image.object, camera, 0, &texture) == FVM_OK);
    CHECK(projected == marker && sample(gl, texture, 16, 24, true));
    for (unsigned field = 0; field < 5; ++field)
    {
        ++camera[field];
        CHECK(fvm_preview::make_camera(camera, prepared));
        CHECK(fvm_preview::admit_direct(*state, camera, prepared, false) == fvm_preview::DirectReady);
        CHECK(projected != marker);
        projected = marker;
        CHECK(fvm_model_texture_draw(renderer, context, image.object, camera, 0, &texture) == FVM_OK);
        CHECK(projected != marker);
        --camera[field];
        projected = marker;
    }
    CHECK(fvm_preview::make_camera(camera, prepared));
    CHECK(fvm_preview::admit_direct(*state, camera, prepared, true) == fvm_preview::DirectReady);
    CHECK(projected != marker);
    projected = marker;
    CHECK(fvm_model_texture_draw(renderer, context, image.object, camera, 1, &texture) == FVM_OK);
    CHECK(projected != marker);
    state->preview_materialized = true;
    CHECK(!fvm_preview::already_admitted(*state, camera, false));
    state->preview_materialized = false;
    ++state->preview_revision;
    projected = marker;
    CHECK(fvm_model_texture_draw(renderer, context, image.object, camera, 0, &texture) == FVM_OK);
    CHECK(projected != marker);
    state->preview_admission = state->preview_revision = 0;
    CHECK(!fvm_preview::already_admitted(*state, camera, false));
    state->preview_revision = state->preview_admission = 2;
    CHECK(fvm_bitmap_publish_write(*image.object) == FVM_OK);
    CHECK(!state->preview_admission && !fvm_preview::already_admitted(*state, camera, false));
    state->preview_projection.clear();
    state->preview_first_corners.clear();
    state->preview_corner_points.clear();
    unsigned int first = 0;
    for (unsigned int i = 0; i < 100; ++i)
    {
        const unsigned int x = i%2U ? 16U : 48U;
        camera[3] = x;
        CHECK(fvm_model_texture_draw(renderer, context, image.object, camera, 0, &texture) == FVM_OK);
        if (!i)
        {
            first = texture;
        }
        CHECK(texture && texture == first);
        GLint bound = 0;
        GLint viewport[4];
        gl->glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &bound);
        gl->glGetIntegerv(GL_VIEWPORT, viewport);
        CHECK(static_cast<GLuint>(bound) == framebuffer && viewport[0] == 2 && viewport[1] == 4 &&
            viewport[2] == 17 && viewport[3] == 19);
        CHECK(sample(gl, texture, x, 24, true) && sample(gl, texture, Edge-x, 24, false));
    }
    /* EN: Render directly into two alternating host-owned textures. The
     * independent host FBO samples the result after the producer fence.
     * RU: Чередовать две текстуры хоста. Отдельный FBO хоста читает
     * результат после барьера рендерера. */
    CHECK(fvm_model_texture_hardware(renderer) == !fvm_egl_software(host));
    GLuint external[2] = {0,0};
    gl->glGenTextures(2, external);
    for (unsigned i = 0; i < 2; ++i)
    {
        gl->glBindTexture(GL_TEXTURE_2D, external[i]);
        gl->glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, Edge, Edge, 0, GL_RGBA, GL_UNSIGNED_BYTE, 0);
        gl->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    }
    for (unsigned i = 0; i < 16; ++i)
    {
        const GLuint name = external[i%2];
        const unsigned int x = (i/2)%2 ? 16U : 48U;
        camera[3] = x;
        gl->glBindTexture(GL_TEXTURE_2D, name);
        CHECK(fvm_model_texture_draw_bound(renderer, context, image.object, camera, 0) == FVM_OK);
        gl->glBindTexture(GL_TEXTURE_2D, 0);
        CHECK(sample(gl, name, x, 24, true) && sample(gl, name, Edge-x, 24, false));
    }
    /* EN: Send the same skin into a host attachment and a shared texture. Reuse
     * the ticket with changed rest positions to simulate two unrelated owners.
     * RU: Вывести позу в текстуру хоста и общую текстуру. Повторить номер сетки
     * с новыми точками, имитируя совпадение номеров у разных владельцев. */
    FvmBitmapSkin &skin = state->skin;
    skin.revision = 1;
    skin.bones = 1;
    const SkinTransform moved = {{1,0,0,0,1,0,0,0,1,0,0,0,1,0,0}};
    const FvmSkinFace face = {{0,1,2},0xff0000};
    const FvmSkinBox box = {{0,-1,0},{2,1,0}};
    skin.palette.push_back(moved);
    skin.faces.push_back(face);
    skin.boxes.push_back(box);
    for (unsigned int i = 0; i < 3; ++i)
    {
        FvmSkinPoint point = {{0,0,0},{0,1},2};
        std::copy(Model[i].position,Model[i].position+3,point.rest);
        skin.points.push_back(point);
    }
    camera[3] = 16;
    gl->glBindTexture(GL_TEXTURE_2D,external[0]);
    CHECK(fvm_model_texture_draw_bound(renderer, context, image.object, camera, 0) == FVM_OK);
    gl->glBindTexture(GL_TEXTURE_2D,0);
    CHECK(sample(gl,external[0],28,24,true) && sample(gl,external[0],16,24,false));
    for (size_t i = 0; i < skin.points.size(); ++i)
    {
        skin.points[i].rest[0] -= 1;
    }
    skin.boxes[0].low[0] -= 1;
    skin.boxes[0].high[0] -= 1;
    CHECK(fvm_model_texture_draw(renderer, context, image.object, camera, 0, &texture) == FVM_OK);
    CHECK(sample(gl,texture,16,24,true) && sample(gl,texture,28,24,false));
    CHECK(!skin.palette.empty());
    CHECK(fvm_model_texture_draw_bound(renderer, context, image.object, camera, 0) == FVM_INVALID_ARGUMENT);
    gl->glBindTexture(GL_TEXTURE_2D, first);
    CHECK(fvm_model_texture_draw_bound(renderer, context, image.object, camera, 0) == FVM_INVALID_ARGUMENT);
    gl->glBindTexture(GL_TEXTURE_2D, 0);
    gl->glDeleteTextures(2,external);
    CHECK(fvm_model_texture_draw(renderer, context, image.object, camera, 1, &texture) == FVM_OK);
    CHECK(sample(gl, texture, 16, 24, false));
    unsigned char pixels[Edge*Edge*4U];
    gl->glReadPixels(0, 0, Edge, Edge, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
    unsigned int hits = 0;
    for (unsigned int i = 0; i < sizeof(pixels); i += 4)
    {
        if (pixels[i+3])
        {
            CHECK(pixels[i] == 123 && pixels[i+1] == 230 && pixels[i+2] == 237 && pixels[i+3] == 255);
            ++hits;
        }
    }
    CHECK(hits > 0);
    /* EN: Wire mode must leave pose data available for a later filled draw.
     * RU: Каркас сохраняет матрицы для следующего прохода с заливкой. */
    CHECK(!skin.palette.empty() && !skin.boxes.empty());
    gl->glBindTexture(GL_TEXTURE_2D, first);
    CHECK(fvm_model_texture_draw_bound(renderer, context, image.object, camera, 1) == FVM_INVALID_ARGUMENT);
    gl->glBindTexture(GL_TEXTURE_2D, 0);
    CHECK(fvm_model_texture_draw(renderer, context, image.object, camera, 0, &texture) == FVM_OK);
    CHECK(sample(gl, texture, 16, 24, true));
    camera[3] = -500;
    CHECK(fvm_model_texture_draw(renderer, context, image.object, camera, 0, &texture) == FVM_OK);
    CHECK(sample(gl, texture, 16, 24, false));
    gl->glReadPixels(0, 0, Edge, Edge, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
    for (unsigned int i = 0; i < sizeof(pixels); ++i)
    {
        CHECK(!pixels[i]);
    }
    camera[2] = 0;
    texture = 0;
    CHECK(fvm_model_texture_draw(renderer, context, image.object, camera, 0, &texture) == FVM_INVALID_ARGUMENT);
    camera[2] = 12;
    camera[3] = 16;
    CHECK(fvm_model_texture_draw(renderer, context, image.object, camera, 2, &texture) == FVM_INVALID_ARGUMENT);
    fvm_egl_leave(host);
    CHECK(fvm_model_texture_draw(renderer, context, image.object, camera, 0, &texture) == FVM_INVALID_ARGUMENT);
    CHECK(!texture && fvm_egl_enter(host));
    CHECK(fvm_model_texture_draw(renderer, context, image.object, camera, 0, &texture) == FVM_OK);
    CHECK(sample(gl, texture, 16, 24, true));
    for (size_t i = 0; i < state->pixels.size(); i += 4)
    {
        CHECK(state->pixels[i] == 0x12 && state->pixels[i+1] == 0x34 &&
            state->pixels[i+2] == 0x56 && state->pixels[i+3] == 255);
    }
    gl->glDeleteFramebuffers(1, &framebuffer);
    fvm_model_texture_close(renderer);
    fvm_model_texture_close(0);
    CHECK(gl->glGetError() == GL_NO_ERROR);
    return true;
}
}


/* EN: Skip only when an ordinary EGL host cannot be created. A sharing
 * failure with the test driver must be visible to the test runner.
 * RU: Пропускать лишь при отсутствии обычного хоста EGL. Отказ общего
 * доступа на тестовом драйвере обязан быть виден тестовой системе. */
int main()
{
    FVM_ModelTexture *unused = 0;
    if (fvm_model_texture_open(&unused) != FVM_UNSUPPORTED || unused)
    {
        return 1;
    }
    char reason[256];
    FvmEgl *host = fvm_egl_open(reason, sizeof(reason));
    if (!host)
    {
        std::printf("No EGL host: %s\n", reason);
        return 77;
    }
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    FVM_Context *context = 0;
    const bool ready = fvm_config_init(&config) == FVM_OK && fvm_runtime_create(&config, &runtime) == FVM_OK &&
        fvm_context_create(runtime, &context) == FVM_OK && fvm_egl_enter(host);
    const bool ok = ready && check(host, context);
    std::printf("Shared texture, 100 host frames on %s: %s\n", fvm_egl_renderer(host), ok ? "PASS" : "FAIL");
    fvm_egl_close(host);
    if (context)
    {
        fvm_context_destroy(context);
    }
    if (runtime)
    {
        fvm_runtime_destroy(runtime);
    }
    return ok ? 0 : 1;
}
