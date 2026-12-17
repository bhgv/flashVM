/* Copyright (c) 2026 bhgv
 * EN: Drive an authored Stage fullscreen request through the SDL owner.
 * RU: Выполнить запрос полноэкранного Stage из SWF через владельца окна SDL.
 */
#include <stdio.h>
#include "../common/sdl_window.c"
#include "flashvm/movieclip.h"
#include "flashvm/avm1.h"
#include "flashvm/standard.h"
#include "flashvm/swf.h"


/* EN: Report the fixture trace for failures at the SDL integration boundary.
 * RU: Вывести трассу SWF для диагностики ошибок на границе интеграции с SDL. */
static FVM_Result trace_test(FVM_Context *context, FVM_Object *self, unsigned int argc,
    const FVM_Value *args, FVM_Value *out, void *userdata)
{
    (void)context;
    (void)self;
    (void)userdata;
    if (argc && args[0].type == FVM_VALUE_STRING)
    {
        fwrite(args[0].string, 1, fvm_value_string_size(args), stderr);
        fputc('\n', stderr);
    }
    fvm_value_undefined(out);
    return FVM_OK;
}

/* EN: Load the small Flex fixture from path into the supplied VM context.
 * RU: Загрузить небольшой тестовый SWF Flex из path в переданный контекст ВМ. */
static FVM_Result load_fixture(FVM_Context *context, const char *path)
{
    unsigned char bytes[8192];
    FILE *input = fopen(path, "rb");
    size_t size;
    int readable;
    if (!input)
    {
        return FVM_NOT_FOUND;
    }
    size = fread(bytes, 1, sizeof(bytes), input);
    readable = size > 0 && feof(input) && !ferror(input);
    fclose(input);
    return readable ? fvm_load_memory(context, bytes, size) : FVM_INVALID_ARGUMENT;
}


/* EN: Send the physical click pair that invokes the SWF's Stage listener.
 * RU: Передать пару событий щелчка, вызывающую слушатель Stage в SWF. */
static int click(FVM_DesktopWindow *view, FVM_Context *context)
{
    SDL_Event event;
    memset(&event, 0, sizeof(event));
    event.type = SDL_MOUSEBUTTONDOWN;
    event.button.button = SDL_BUTTON_LEFT;
    event.button.x = event.button.y = 40;
    if (!handle_event(view, &event))
    {
        return 0;
    }
    event.type = SDL_MOUSEBUTTONUP;
    return handle_event(view, &event) && fvm_desktop_window_pump_input(view, context, 0, 0) == FVM_OK;
}


/* EN: Check projected geometry, resize the intermediate raster and replay one native motion.
 * RU: Сверить проекцию, сменить размер промежуточного растра и провести движение мыши. */
static int check_crop(FVM_DesktopWindow *view, FVM_Context *context)
{
    FVM_RasterSurface surface = {NULL, 0, 0, 0};
    FVM_Affine transform = {1, 0, 0, 1, 0, 0};
    SDL_Event event;
    double x, y;
    int valid;
    if (!fvm_desktop_window_stage_raster(view, &surface, &transform))
    {
        return 0;
    }
    valid = surface.width == 280 && surface.height == 180 && transform.x0 == -30 && transform.y0 == -20;
    free(surface.pixels);
    memset(&event, 0, sizeof(event));
    event.type = SDL_MOUSEMOTION;
    event.motion.x = view->stage_window_width / 2;
    event.motion.y = view->stage_window_height / 2;
    return valid && handle_event(view, &event) &&
        fvm_desktop_window_pump_input(view, context, 0, 0) == FVM_OK &&
        fvm_input_get_pointer(context, &x, &y) == FVM_OK &&
        fabs(x - 170) < 1 && fabs(y - 110) < 1;
}


/* EN: Exercise SDL entry, crop and Escape on its dummy display with the same SWF.
 * RU: Проверить переход, область показа и Escape с тем же SWF на виртуальном дисплее SDL. */
static int verify(FVM_DesktopWindow *view, FVM_Context *context, const char *fixture)
{
    SDL_Event event;
    FVM_Object *root = NULL;
    if (load_fixture(context, fixture) != FVM_OK || fvm_standard_install(context) != FVM_OK ||
        fvm_swf_root(context, &root) != FVM_OK || fvm_desktop_window_sync_stage(view, context) != FVM_OK ||
        fvm_avm1_set_trace_rooted(context, trace_test, NULL, NULL) != FVM_OK ||
        fvm_movieclip_advance(context, root, 1) != FVM_OK)
    {
        fprintf(stderr, "Cannot start fullscreen SWF\n");
        return 0;
    }
    if (view->stage_fullscreen.active || !click(view, context) ||
        fvm_desktop_window_sync_stage(view, context) != FVM_OK || !view->stage_fullscreen.cropped ||
        !(SDL_GetWindowFlags(view->window) & SDL_WINDOW_FULLSCREEN))
    {
        fprintf(stderr, "Click did not establish the cropped fullscreen mode (active=%d, cropped=%d, flags=%lu)\n",
                view->stage_fullscreen.active, view->stage_fullscreen.cropped, (unsigned long)SDL_GetWindowFlags(view->window));
        return 0;
    }
    if (!check_crop(view, context) || fvm_stage_prepare_render(context) != FVM_OK)
    {
        fprintf(stderr, "Cropped SDL raster or pointer transform is invalid\n");
        return 0;
    }
    memset(&event, 0, sizeof(event));
    event.type = SDL_KEYDOWN;
    event.key.keysym.sym = SDLK_a;
    if (!handle_event(view, &event) || view->event_count)
    {
        return 0;
    }
    event.key.keysym.sym = SDLK_LEFT;
    if (!handle_event(view, &event) || view->event_count != 1 ||
        fvm_desktop_window_pump_input(view, context, 0, 0) != FVM_OK)
    {
        return 0;
    }
    event.key.keysym.sym = SDLK_ESCAPE;
    return handle_event(view, &event) && !(SDL_GetWindowFlags(view->window) & SDL_WINDOW_FULLSCREEN) &&
        fvm_desktop_window_sync_stage(view, context) == FVM_OK && !view->stage_fullscreen.active &&
        !view->stage_fullscreen.cropped && fvm_stage_prepare_render(context) == FVM_OK;
}


/* EN: Run the fixture argument on the dummy SDL display and release all host resources.
 * RU: Выполнить SWF из аргумента на виртуальном дисплее SDL и освободить ресурсы хоста. */
int main(int argc, char **argv)
{
    FVM_DesktopWindow *view;
    FVM_Context *context = NULL;
    FVM_Runtime *runtime = NULL;
    FVM_Config config;
    int passed;
    if (argc != 2 || SDL_setenv("SDL_VIDEODRIVER", "dummy", 1) != 0 ||
        fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return EXIT_FAILURE;
    }
    view = fvm_desktop_window_open("fullscreen-fixture", 320, 240);
    passed = view && fvm_context_create(runtime, &context) == FVM_OK && verify(view, context, argv[1]);
    if (context)
    {
        fvm_context_destroy(context);
    }
    fvm_desktop_window_close(view);
    fvm_runtime_destroy(runtime);
    if (!passed)
    {
        fprintf(stderr, "SDL fullscreen, crop, keyboard or exit failed: %s\n", SDL_GetError());
    }
    return passed ? EXIT_SUCCESS : EXIT_FAILURE;
}
