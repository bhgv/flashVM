/* Copyright (c) 2027 bhgv
 * EN: Shared texture ownership stays on the SDL thread. A queued raster
 * cannot change the image used by expose events until both planes arrive.
 * RU: Общие текстуры остаются в потоке SDL. Перерисовка окна использует
 * прежний кадр до получения обоих слоёв от растеризатора. */


/* EN: Drop the overlay snapshot on resize, failed delivery or return to ordinary frames.
 * RU: Удалить снимок при смене размера, ошибке вывода или возврате к обычным кадрам. */
static void forget_model_front(FVM_DesktopWindow *view)
{
    free(view->front_pixels);
    view->front_pixels = NULL;
    view->model_visible = 0;
}


/* [GC:] EN: Release shared storage before its host context.
 * RU: Освободить общую память до контекста хоста. */
static void close_models(FVM_DesktopWindow *view)
{
    if (view->producer)
    {
        if (view->model_frames)
        {
            SDL_Log("FlashVM direct model hardware=%d frames=%lu",
                fvm_model_texture_hardware(view->producer), view->model_frames);
            view->model_frames = 0;
        }
        fvm_model_texture_close(view->producer);
        view->producer = NULL;
    }
    forget_model_front(view);
    if (view->model_front)
    {
        SDL_DestroyTexture(view->model_front);
        view->model_front = NULL;
    }
    if (view->model_shown)
    {
        SDL_DestroyTexture(view->model_shown);
        view->model_shown = NULL;
    }
    if (view->model_next)
    {
        SDL_DestroyTexture(view->model_next);
        view->model_next = NULL;
    }
}


/* [GC:] EN: Request ES3 only for a suitable driver. Preserve explicit SDL choices.
 * RU: Запросить ES3 только при подходящем драйвере с учётом настроек SDL. */
static void open_models(FVM_DesktopWindow *view, const char *title, int policy)
{
    const char *hint = SDL_GetHint(SDL_HINT_RENDER_DRIVER);
    int i, major = 2, minor = 1, profile = 0;
    SDL_RendererInfo driver;
    FVM_Stage3DRendererInfo info;
    if (policy == FVM_STAGE3D_CPU || (hint && *hint && strcmp(hint, "opengles2")))
    {
        return;
    }
    memset(&info, 0, sizeof(info));
    info.struct_size = sizeof(info);
    if (policy != FVM_STAGE3D_ALLOW_SOFTWARE_GL &&
        (fvm_stage3d_probe_renderer(policy, &info) != FVM_OK || !info.hardware))
    {
        return;
    }
    for (i = 0; i < SDL_GetNumRenderDrivers(); ++i)
    {
        if (SDL_GetRenderDriverInfo(i, &driver) != 0 || strcmp(driver.name, "opengles2"))
        {
            continue;
        }
        SDL_GL_GetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, &profile);
        SDL_GL_GetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, &major);
        SDL_GL_GetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, &minor);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
        view->window = SDL_CreateWindow(title, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
            (int)view->logical_width, (int)view->logical_height, SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIDDEN);
        if (view->window)
        {
            view->renderer = SDL_CreateRenderer(view->window, i, 0);
        }
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, profile);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, major);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, minor);
        if (view->renderer && fvm_model_texture_open(&view->producer) == FVM_OK &&
            (policy == FVM_STAGE3D_ALLOW_SOFTWARE_GL || fvm_model_texture_hardware(view->producer)))
        {
            SDL_ShowWindow(view->window);
            return;
        }
        close_models(view);
        if (view->renderer)
        {
            SDL_DestroyRenderer(view->renderer);
            view->renderer = NULL;
        }
        if (view->window)
        {
            SDL_DestroyWindow(view->window);
            view->window = NULL;
        }
        return;
    }
}


/* [GC:] EN: Reuse matching storage or allocate a replacement before retiring it.
 * RU: При смене размера сначала выделить новую текстуру. */
static int model_storage(FVM_DesktopWindow *view, SDL_Texture **slot, int w, int h, int usage)
{
    int width, height;
    SDL_Texture *texture;
    if (*slot && SDL_QueryTexture(*slot, NULL, NULL, &width, &height) == 0 && width == w && height == h)
    {
        return 1;
    }
    texture = SDL_CreateTexture(view->renderer, SDL_PIXELFORMAT_RGBA32, usage, w, h);
    if (!texture)
    {
        return 0;
    }
    if (SDL_SetTextureBlendMode(texture, SDL_BLENDMODE_BLEND) != 0)
    {
        SDL_DestroyTexture(texture);
        return 0;
    }
    if (slot == &view->model_front)
    {
        forget_model_front(view);
    }
    if (*slot)
    {
        SDL_DestroyTexture(*slot);
    }
    *slot = texture;
    return 1;
}


/* EN/RU: Contract/Договор — window_model.h. */
int fvm_desktop_window_model_path(const FVM_DesktopWindow *view)
{
    return view && view->producer && !view->classic_stage && !view->texture_invalid ?
        (fvm_model_texture_hardware(view->producer) ? 4 : 5) : 0;
}


/* [GC:] EN/RU: Contract/Договор — window_model.h. */
int fvm_desktop_window_model_stage(void *host, FVM_Context *context, FVM_Object *bitmap, const double *pose,
    int wire, int x, int y, unsigned width, unsigned height)
{
    FVM_DesktopWindow *view = (FVM_DesktopWindow *)host;
    FVM_Result result;
    if (!fvm_desktop_window_model_path(view) || width > INT_MAX || height > INT_MAX ||
        !model_storage(view, &view->model_next, (int)width, (int)height, SDL_TEXTUREACCESS_STATIC) ||
        !model_storage(view, &view->model_front, (int)view->logical_width, (int)view->logical_height,
            SDL_TEXTUREACCESS_STREAMING) || SDL_GL_BindTexture(view->model_next, NULL, NULL) != 0)
    {
        return 0;
    }
    result = fvm_model_texture_draw_bound(view->producer, context, bitmap, pose, wire);
    if (SDL_GL_UnbindTexture(view->model_next) != 0 || result != FVM_OK)
    {
        return 0;
    }
    view->model_position.x = x;
    view->model_position.y = y;
    view->model_position.w = (int)width;
    view->model_position.h = (int)height;
    return 1;
}


/* EN: Save a packed copy if memory permits. Otherwise upload the whole overlay.
 * RU: По возможности сохранить плотную копию, иначе передавать весь слой. */
static FVM_Result update_model_front(const FVM_RasterSurface *front, void *host)
{
    FVM_DesktopWindow *view = (FVM_DesktopWindow *)host;
    SDL_Rect all;
    if (front->width != view->logical_width || front->height != view->logical_height ||
        front->stride > INT_MAX || !model_storage(view, &view->model_front,
            (int)front->width, (int)front->height, SDL_TEXTUREACCESS_STREAMING))
    {
        return FVM_ERROR;
    }
    if (view->front_pixels)
    {
        if (update_changed_bands(view->model_front, view->front_pixels, front, 0) >= 0)
        {
            return FVM_OK;
        }
    }
    else
    {
        all.x = all.y = 0;
        all.w = (int)front->width;
        all.h = (int)front->height;
        view->front_pixels = malloc((size_t)front->width * front->height * FVM_DESKTOP_RGBA_BYTES);
        if (upload_band(view->model_front, front, &all, view->front_pixels))
        {
            return FVM_OK;
        }
    }
    forget_model_front(view);
    return FVM_ERROR;
}


/* EN: Borrow both validated planes for a synchronous SDL presentation.
 * RU: Заимствовать два проверенных слоя на время синхронного вывода SDL. */
typedef struct
{
    FVM_DesktopWindow *view; /* Destination / Окно вывода. */
    const FVM_RasterSurface *front; /* Overlay above geometry / Слой над моделью. */
    size_t bytes; /* Common plane capacity / Ёмкость каждого слоя. */
} ModelPresentation;


/* EN: Validate both layers before updating the retained image or switching poses.
 * RU: Проверить оба слоя до обновления сохранённого кадра и смены позы. */
static FVM_Result present_model_layers(const FVM_RasterSurface *rear, void *host)
{
    ModelPresentation *layers = (ModelPresentation *)host;
    FVM_DesktopWindow *view = layers->view;
    CameraPresentation camera;
    SDL_Texture *old;
    if (rear->width != view->logical_width || rear->height != view->logical_height ||
        rear->stride > INT_MAX || fvm_host_present(layers->front, layers->bytes,
            update_model_front, view) != FVM_OK)
    {
        return FVM_ERROR;
    }
    camera.view = view;
    camera.previous = NULL;
    camera.exchange = 0;
    old = view->model_shown;
    view->model_shown = view->model_next;
    view->model_next = old;
    view->model_dest = view->model_position;
    view->model_visible = 1;
    if (present_sdl_delta(rear, &camera) != FVM_OK)
    {
        forget_model_front(view);
        return FVM_ERROR;
    }
    if (view->model_frames != ULONG_MAX)
    {
        ++view->model_frames;
    }
    return FVM_OK;
}


/* EN/RU: Contract/Договор — window_model.h. */
int fvm_desktop_window_present_model(FVM_DesktopWindow *view, const FVM_RasterSurface *rear,
    size_t bytes, const FVM_RasterSurface *front)
{
    ModelPresentation layers;
    layers.view = view;
    layers.front = front;
    layers.bytes = bytes;
    return view && view->model_next &&
        fvm_host_present(rear, bytes, present_model_layers, &layers) == FVM_OK;
}
