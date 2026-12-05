/* Copyright (c) 2026 bhgv
 * EN: Draw retained FlashVM MovieClip textures using SDL3's GPU renderer.
 * RU: Рисовать сохранённые текстуры MovieClip через GPU-рендерер SDL3.
 */
#include "../common/layer_scene.h"
#include "flashvm/gc.h"
#include "flashvm/host_layers.h"
#include "flashvm/standard.h"
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


/* EN: One GPU texture in a painter slot. / RU: GPU-текстура позиции рисования. */
typedef struct Slot
{
    SDL_Texture *texture;   /* Owned until the size changes or the renderer is destroyed. */
    unsigned width;         /* Texture width in pixels. */
    unsigned height;        /* Texture height in pixels. */
    unsigned long revision; /* Last uploaded clip revision. */
} Slot;


/* EN: Resources confined to the GUI and VM owner thread.
 * RU: Ресурсы доступны только потоку интерфейса и VM. */
typedef struct Demo
{
    SDL_Renderer *renderer;           /* Owns the textures on this rendering device. */
    FVM_Runtime *runtime;             /* Owns the VM runtime. */
    FVM_Context *context;             /* Owns the demo's VM objects. */
    FVM_Object *root;                 /* Pinned by the context until shutdown. */
    FVM_Object *window;               /* Borrowed clip kept alive by root. */
    FVM_HostLayers *layers;           /* Owned cache of clip-local images. */
    FVM_Affine pose;                  /* Current transform of the movable clip. */
    Slot slots[FVM_HOST_LAYER_LIMIT]; /* One texture per painter slot. */
    unsigned uploads;                /* Count of successful source texture uploads. */
    bool dragging;                    /* Primary pointer has grabbed the movable clip. */
} Demo;


/* EN: Upload pixels from layer if the slot has changed, then draw its affine quad.
 * Return false on SDL failure. Both pointers are valid only on the owner thread.
 * RU: Загрузить изменённые пиксели слоя и нарисовать его аффинный четырёхугольник.
 * При ошибке SDL вернуть false. Оба указателя используются в потоке-владельце. */
static bool draw_layer(Demo *demo, Slot *slot, const FVM_HostLayer *layer)
{
    static const int indices[] = {0, 1, 2, 0, 2, 3}; /* Two triangles of the clip quad. */
    static const SDL_FPoint uv[] = {{0, 0}, {1, 0}, {1, 1}, {0, 1}}; /* Texture corners. */
    SDL_Vertex vertices[4]; /* Transformed vertices copied by SDL. */
    unsigned i;             /* Next corner to transform. */
    if (!layer->visible)
    {
        return true;
    }
    if (!slot->texture || slot->width != layer->width || slot->height != layer->height)
    {
        SDL_DestroyTexture(slot->texture);
        slot->texture = SDL_CreateTexture(demo->renderer, SDL_PIXELFORMAT_RGBA32,
            SDL_TEXTUREACCESS_STATIC, (int)layer->width, (int)layer->height);
        if (!slot->texture || !SDL_SetTextureBlendMode(slot->texture, SDL_BLENDMODE_BLEND))
        {
            return false;
        }
        slot->width = layer->width;
        slot->height = layer->height;
        slot->revision = 0;
    }
    if (slot->revision != layer->revision)
    {
        if (!SDL_UpdateTexture(slot->texture, NULL, layer->pixels, (int)layer->stride))
        {
            return false;
        }
        slot->revision = layer->revision;
        ++demo->uploads;
    }
    for (i = 0; i < 4; ++i)
    {
        const double x = uv[i].x * layer->width;  /* Local texture X. */
        const double y = uv[i].y * layer->height; /* Local texture Y. */
        vertices[i].position.x = (float)(layer->world.xx * x + layer->world.xy * y + layer->world.x0);
        vertices[i].position.y = (float)(layer->world.yx * x + layer->world.yy * y + layer->world.y0);
        vertices[i].tex_coord = uv[i];
        vertices[i].color = (SDL_FColor){1, 1, 1, layer->opacity / 255.0f};
    }
    return SDL_RenderGeometry(demo->renderer, slot->texture, vertices, 4, indices, 6);
}


/* EN: Refresh the MovieClip snapshot and submit all visible layers in painter order.
 * The caller presents or reads back the result. Return false on VM or SDL error.
 * RU: Обновить снимок MovieClip и нарисовать видимые слои по порядку. Вывод или
 * чтение пикселей выполняет вызывающий. При ошибке VM или SDL вернуть false. */
static bool draw(Demo *demo)
{
    const FVM_Result update = fvm_host_layers_update(demo->layers, demo->context, demo->root);
    unsigned i;
    if (update != FVM_OK)
    {
        SDL_SetError("FlashVM layer update failed (%d)", (int)update);
        return false;
    }
    if (!SDL_SetRenderDrawColor(demo->renderer, 0, 0, 0, 255) || !SDL_RenderClear(demo->renderer))
    {
        return false;
    }
    for (i = 0; i < FVM_HOST_LAYER_LIMIT; ++i)
    {
        FVM_HostLayer layer;
        const FVM_Result result = fvm_host_layers_get(demo->layers, i, &layer);
        if (result == FVM_NOT_FOUND)
        {
            break;
        }
        if (result != FVM_OK)
        {
            SDL_SetError("FlashVM layer lookup failed (%d)", (int)result);
            return false;
        }
        if (!draw_layer(demo, &demo->slots[i], &layer))
        {
            return false;
        }
    }
    return true;
}


/* EN: Check whether stage coordinates hit the movable clip's Flash shape.
 * RU: Проверить попадание координат сцены в форму подвижного клипа Flash. */
static bool hit(Demo *demo, float x, float y)
{
    FVM_Value args[3], hit_result;
    fvm_value_number(args, x);
    fvm_value_number(args + 1, y);
    fvm_value_boolean(args + 2, 1);
    return fvm_object_call(demo->context, demo->window, "hitTest", 3, args, &hit_result) == FVM_OK &&
        hit_result.type == FVM_VALUE_BOOLEAN && hit_result.boolean;
}


/* EN: Move, scale and fade the same window as the Clutter smoke demo. Verify the
 * blended GPU pixel and check that all original textures stayed resident.
 * RU: Сдвинуть, масштабировать и затенить окно как в тесте Clutter. Проверить
 * смешанный GPU-пиксель и отсутствие повторной загрузки текстур. */
static bool smoke(Demo *demo)
{
    const SDL_Rect sample = {265, 90, 1, 1}; /* Logical pixel on the moved window header. */
    SDL_Surface *pixels;
    Uint8 red, green, blue, alpha;
    bool passed;
    if (demo->uploads != 4)
    {
        return SDL_SetError("Expected 4 initial uploads, got %u", demo->uploads);
    }
    demo->pose.xx = demo->pose.yy = 1.25;
    demo->pose.x0 = 240;
    demo->pose.y0 = 70;
    if (layer_scene_number(demo->context, demo->window, "hostLayerOpacity", 50) != FVM_OK ||
        fvm_movieclip_set_matrix(demo->context, demo->window, &demo->pose) != FVM_OK)
    {
        return SDL_SetError("FlashVM smoke transform failed");
    }
    if (!draw(demo))
    {
        return false;
    }
    pixels = SDL_RenderReadPixels(demo->renderer, &sample);
    if (!pixels)
    {
        return false;
    }
    passed = SDL_ReadSurfacePixel(pixels, 0, 0, &red, &green, &blue, &alpha);
    SDL_DestroySurface(pixels);
    if (!passed)
    {
        return false;
    }
    if (demo->uploads != 4 || red < 40 || red > 110 ||
        !hit(demo, 265, 90) || hit(demo, 160, 110))
    {
        return SDL_SetError("Layer smoke mismatch: %u uploads, pixel %u,%u,%u,%u",
            demo->uploads, (unsigned)red, (unsigned)green, (unsigned)blue, (unsigned)alpha);
    }
    if (!SDL_RenderPresent(demo->renderer))
    {
        return false;
    }
    puts("PASS four GPU textures, zero repeat uploads, transformed hit and blended pixel");
    return true;
}


/* EN: Run the blocking event loop on the window thread. Return false on input,
 * rendering or VM failure. Mouse drag and wheel change the clip transform.
 * RU: Выполнять цикл событий в потоке окна. Вернуть false при ошибке ввода,
 * отрисовки или VM. Перетаскивание и колесо меняют преобразование клипа. */
static bool interact(Demo *demo)
{
    SDL_Event event;
    while (SDL_WaitEvent(&event))
    {
        bool moved = false;
        if (event.type == SDL_EVENT_QUIT || event.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED)
        {
            return true;
        }
        if (!SDL_ConvertEventToRenderCoordinates(demo->renderer, &event))
        {
            return false;
        }
        switch (event.type)
        {
            case SDL_EVENT_MOUSE_BUTTON_DOWN:
                if (event.button.button == SDL_BUTTON_LEFT)
                {
                    demo->dragging = hit(demo, event.button.x, event.button.y);
                }
                break;
            case SDL_EVENT_MOUSE_BUTTON_UP:
            case SDL_EVENT_WINDOW_FOCUS_LOST:
                demo->dragging = false;
                break;
            case SDL_EVENT_MOUSE_MOTION:
                if (demo->dragging)
                {
                    demo->pose.x0 += event.motion.xrel;
                    demo->pose.y0 += event.motion.yrel;
                    moved = true;
                }
                break;
            case SDL_EVENT_MOUSE_WHEEL:
                if (hit(demo, event.wheel.mouse_x, event.wheel.mouse_y) && event.wheel.y)
                {
                    double scale = demo->pose.xx * (event.wheel.y > 0 ? 1.125 : 1.0 / 1.125);
                    if (scale >= 0.5 && scale <= 2.0)
                    {
                        demo->pose.xx = demo->pose.yy = scale;
                        moved = true;
                    }
                }
                break;
        }
        if (moved && fvm_movieclip_set_matrix(demo->context, demo->window, &demo->pose) != FVM_OK)
        {
            return SDL_SetError("FlashVM pointer transform failed");
        }
        if ((moved || event.type == SDL_EVENT_WINDOW_EXPOSED || event.type == SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED) &&
            (!draw(demo) || !SDL_RenderPresent(demo->renderer)))
        {
            return false;
        }
    }
    return false;
}


/* EN: Open a GPU-backed window and own SDL and VM cleanup. --smoke checks the demo
 * and exits. Return EXIT_FAILURE if setup, input or drawing fails.
 * RU: Открыть окно GPU и освободить SDL и VM. --smoke проверяет демо и завершает
 * работу. Вернуть EXIT_FAILURE при ошибке настройки, ввода или отрисовки. */
int main(int argc, char **argv)
{
    Demo demo = {0};
    FVM_Config config;
    SDL_Window *window = NULL;
    SDL_GPUDevice *device = NULL;
    bool ok = false;
    const bool run_smoke = argc == 2 && !strcmp(argv[1], "--smoke");
    if (argc != 1 && !run_smoke)
    {
        fprintf(stderr, "Usage: %s [--smoke]\n", argv[0]);
        return EXIT_FAILURE;
    }
    if (!SDL_Init(SDL_INIT_VIDEO))
    {
        goto done;
    }
    window = SDL_CreateWindow("FlashVM | SDL3 GPU MovieClip layers", DESKTOP_WIDTH, DESKTOP_HEIGHT,
        SDL_WINDOW_RESIZABLE);
    if (!window)
    {
        goto done;
    }
    demo.renderer = SDL_CreateGPURenderer(NULL, window);
    if (!demo.renderer)
    {
        goto done;
    }
    device = SDL_GetGPURendererDevice(demo.renderer);
    if (!device || !SDL_SetRenderLogicalPresentation(demo.renderer, DESKTOP_WIDTH, DESKTOP_HEIGHT,
        SDL_LOGICAL_PRESENTATION_LETTERBOX))
    {
        goto done;
    }
    printf("SDL3 GPU driver: %s\n", SDL_GetGPUDeviceDriver(device));
    if (fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &demo.runtime) != FVM_OK ||
        fvm_context_create(demo.runtime, &demo.context) != FVM_OK || fvm_standard_install(demo.context) != FVM_OK ||
        fvm_movieclip_create(demo.context, "stage", 1, &demo.root) != FVM_OK ||
        fvm_gc_pin(demo.context, demo.root) != FVM_OK || fvm_host_layers_create(&demo.layers) != FVM_OK ||
        layer_scene_create(demo.context, demo.root, &demo.window, &demo.pose) != FVM_OK)
    {
        SDL_SetError("Cannot initialize the FlashVM demonstration scene");
        goto done;
    }
    ok = draw(&demo) && SDL_RenderPresent(demo.renderer) && (run_smoke ? smoke(&demo) : interact(&demo));

done:
    if (!ok)
    {
        fprintf(stderr, "SDL3 GPU: %s\n", SDL_GetError());
    }
    fvm_host_layers_destroy(demo.layers);
    if (demo.context)
    {
        fvm_context_destroy(demo.context);
    }
    if (demo.runtime)
    {
        fvm_runtime_destroy(demo.runtime);
    }
    SDL_DestroyRenderer(demo.renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
