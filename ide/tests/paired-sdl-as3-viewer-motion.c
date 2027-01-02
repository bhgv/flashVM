/* Copyright (c) 2027 bhgv
 * EN: Live paired IDE test: load a mesh and independent motion through the common chooser,
 * play the clip and observe changing model pixels, then pause and close.
 * RU: Парный тест IDE: открыть сетку и отдельное движение через общий диалог,
 * воспроизвести клип, проверить изменение пикселей модели, поставить паузу.
 */
#include "paired-sdl-as3-input.h"

extern void SDLCALL __real_SDL_RenderPresent(SDL_Renderer *renderer);


/* EN: Hash the inner viewport only. Optionally save the initial viewport for inspection.
 * RU: Хэшировать только внутренний просмотр. При необходимости сохранить исходный кадр. */
static unsigned long viewport(SDL_Renderer *renderer, const char *path)
{
    enum { W = 490, H = 270 };
    static unsigned char pixels[W * H * 3]; /* EN/RU: Owner raster / растр владельца. */
    const SDL_Rect region = {270,190,W,H};
    unsigned long hash = 2166136261U;
    size_t i;
    if (SDL_RenderReadPixels(renderer,&region,SDL_PIXELFORMAT_RGB24,pixels,W*3) != 0)
    {
        return 0;
    }
    for (i=0;i<sizeof(pixels);++i)
    {
        hash = (hash ^ pixels[i])*16777619U;
    }
    if (path)
    {
        SDL_Surface *surface = SDL_CreateRGBSurfaceWithFormatFrom(pixels,W,H,24,W*3,SDL_PIXELFORMAT_RGB24);
        if (surface)
        {
            SDL_SaveBMP(surface,path);
            SDL_FreeSurface(surface);
        }
    }
    return hash;
}


/* EN: Submit the exact rooted path in the viewer's embedded universal chooser.
 * RU: Передать точный абсолютный путь в общий диалог просмотрщика. */
static void choose(const char *path)
{
    click(430,141);
    select_all();
    type_text(path);
    click(740,528);
}


/* EN: Persist optional measurements outside the repository. No diagnostic file
 * is required for test success.
 * RU: Сохранить необязательные измерения вне репозитория. Тест не зависит от файла. */
static void measurement(const char *label, unsigned int a, unsigned int b)
{
    const char *path = getenv("FVM_TEST_ASSET_METRICS");
    FILE *out = path ? fopen(path,"a") : NULL;
    if (out)
    {
        fprintf(out,"%s %u %u\n",label,a,b);
        fclose(out);
    }
}


/* EN: Observe the meter in the shared dialog before the model replaces it.
 * RU: Увидеть индикатор в общем диалоге до замены его моделью. */
static int loading_meter(SDL_Renderer *renderer)
{
    int y;
    for (y=499;y<=511;++y)
    {
        const unsigned int c = pixel(renderer,235,y);
        if (c == 0xc3d3de || c == 0x2269ae)
        {
            return 1;
        }
    }
    return 0;
}


/* EN: Capture the test renderer, including the chooser's progress or error
 * message. No capture is attempted without an explicit diagnostic destination.
 * RU: Снять тестовое окно вместе с прогрессом или ошибкой в диалоге.
 * Без явного пути для диагностики снимок не создаётся. */
static void waiting_screen(SDL_Renderer *renderer)
{
    const char *path = getenv("FVM_TEST_ASSET_WAIT_SHOT");
    SDL_Surface *surface;
    int width, height;
    if (!path || !*path)
    {
        return;
    }
    if (SDL_GetRendererOutputSize(renderer,&width,&height) != 0)
    {
        fprintf(stderr,"motion screen dimensions: %s\n",SDL_GetError());
        return;
    }
    surface = SDL_CreateRGBSurfaceWithFormat(0,width,height,24,SDL_PIXELFORMAT_RGB24);
    if (!surface || SDL_RenderReadPixels(renderer,NULL,SDL_PIXELFORMAT_RGB24,surface->pixels,surface->pitch) != 0 ||
        SDL_SaveBMP(surface,path) != 0)
    {
        fprintf(stderr,"motion screen capture: %s\n",SDL_GetError());
    }
    if (surface)
    {
        SDL_FreeSurface(surface);
    }
}


/* EN: Leave an unbuffered checkpoint in the provider trace even if no
 * further frame arrives. Periodic diagnostics never advance the scenario.
 * RU: Сохранить последний этап в журнале даже при отсутствии следующего
 * кадра. Периодическая диагностика не переключает этапы теста. */
static void motion_checkpoint(SDL_Renderer *renderer, int step, int repeated, unsigned changes)
{
    static const char *const phases[] = {
        "desktop","menu","viewer","model-dialog","model-load",
        "motion-dialog","motion-load","playback","pause","close"
    };
    static int previous = -1;
    static Uint32 entered, last, interval;
    const Uint32 now = SDL_GetTicks();
    if (previous < 0)
    {
        const char *option = getenv("FVM_TEST_ASSET_WAIT_MS");
        const unsigned long value = option ? strtoul(option,NULL,10) : 0;
        interval = value > 0 && value <= 300000UL ? (Uint32)value : 10000U;
    }
    if (step != previous)
    {
        previous = step;
        entered = now;
    }
    else if (now-last < interval)
    {
        return;
    }
    last = now;
    fprintf(stderr,"motion phase=%s clip=%d wait_ms=%u changes=%u at_ms=%u\n",
        step >= 0 && (size_t)step < sizeof(phases)/sizeof(phases[0]) ? phases[step] : "finished",
        repeated+1,(unsigned)(now-entered),changes,(unsigned)now);
    fflush(stderr);
    if (now-entered >= interval)
    {
        waiting_screen(renderer);
    }
}


/* EN: Advance the scenario at actual displayed frames. Count unique pose updates
 * over an observed playback interval, not synthetic GPU completions.
 * RU: Продвигать сценарий по реальным кадрам. Считать различные позы за
 * интервал воспроизведения, не синтетические завершения GPU. */
static void motion(SDL_Renderer *renderer)
{
    static int step, saw_loading, repeated;
    static unsigned int round; /* EN/RU: Finished model load cycles / завершённые загрузки. */
    const char *limit = getenv("FVM_TEST_ASSET_ROUNDS");
    const char *next = getenv("FVM_TEST_ASSET_NEXT"); /* EN/RU: Clip changes / Смены клипа. */
    const char *alternate = getenv("FVM_TEST_ASSET_ALTERNATE");
    const char *model = getenv("FVM_TEST_ASSET_MODEL");
    static unsigned long prior;
    static unsigned int changes, began, load_begin;
    const int embedded = getenv("FVM_TEST_ASSET_EMBEDDED") != NULL;
    unsigned long now;
    motion_checkpoint(renderer,step,repeated,changes);
    switch (step)
    {
    case 0:
        if (pixel(renderer,342,230) != 0x384862) { return; }
        click(969,93);
        break;
    case 1:
        if (pixel(renderer,950,84) != 0xffd488) { return; }
        click(882,93);
        break;
    case 2:
        if (pixel(renderer,230,141) != 0xf6f9fc) { return; }
        prior = viewport(renderer,0);
        click(248,142);
        break;
    case 3:
        if (pixel(renderer,209,119) != 0xeaf0f6) { return; }
        load_begin = SDL_GetTicks();
        if (alternate && round % 2)
        {
            model = alternate;
        }
        choose(model ? model : "/model.smd");
        break;
    case 4:
        if (pixel(renderer,209,119) == 0xeaf0f6) {
            saw_loading |= loading_meter(renderer);
            return;
        }
        if (pixel(renderer,230,141) != 0xf6f9fc) { return; }
        now = viewport(renderer,getenv("FVM_TEST_ASSET_SHOT"));
        if (!now || now == prior) { return; }
        if (!saw_loading)
        {
            fprintf(stderr,"FAIL no visible loading meter\n");
            exit(1);
        }
        puts("PASS visible loading meter");
        printf("mesh first visible ms=%u\n", SDL_GetTicks()-load_begin);
        measurement("load_ms",SDL_GetTicks()-load_begin,0);
        if (getenv("FVM_TEST_ASSET_STATIC"))
        {
            puts("PASS shared static model file dialog");
            ++round;
            if (limit && round < strtoul(limit,NULL,10))
            {
                prior = now;
                saw_loading = 0;
                step = 3;
                click(248,142);
                return;
            }
            close_native_window(renderer);
            step = 9;
            return;
        }
        if (embedded)
        {
            prior = now;
            began = SDL_GetTicks();
            click(780,142);
            step = 7;
            return;
        }
        click(600,142);
        break;
    case 5:
        if (pixel(renderer,209,119) != 0xeaf0f6) { return; }
        choose(getenv("FVM_TEST_ASSET_MOTION") ? getenv("FVM_TEST_ASSET_MOTION") : "/motion.bvh");
        break;
    case 6:
        if (pixel(renderer,209,119) == 0xeaf0f6 || pixel(renderer,230,141) != 0xf6f9fc) { return; }
        prior=viewport(renderer,0);
        began=SDL_GetTicks();
        click(780,142);
        break;
    case 7:
        now=viewport(renderer,0);
        if (now && now!=prior)
        {
            ++changes;
            prior=now;
        }
        if (SDL_GetTicks()-began < 2000 || changes < 3) { return; }
        printf("motion changed=%u elapsed_ms=%u\n",changes,SDL_GetTicks()-began);
        measurement("changed_frames",changes,SDL_GetTicks()-began);
        click(780,142);
        break;
    case 8:
        /* EN: Use Clip+ for a snapshot or reopen the clip file to test a fresh VFS read.
         * RU: «Клип+» берёт снимок. Повторный выбор проверяет чтение из VFS. */
        if (repeated)
        {
            puts("PASS next clip playback");
        }
        if (next && (unsigned int)repeated < strtoul(next,NULL,10) && repeated < 50)
        {
            ++repeated;
            changes = 0;
            if (embedded || getenv("FVM_TEST_ASSET_CYCLE"))
            {
                /* EN: Require the gutter and the second button. A full-width
                 * Reset would otherwise resume the old animation unnoticed.
                 * RU: Проверить зазор и вторую кнопку. Полноразмерный
                 * «Сброс» иначе позволил бы незаметно повторить старый клип. */
                if (pixel(renderer,749,523) != 0x102338 || pixel(renderer,760,519) != 0xf6f9fc)
                {
                    fprintf(stderr,"FAIL missing Clip+ beside Reset\n");
                    exit(1);
                }
                step = 6;
                click(780,528);
            }
            else
            {
                step = 5;
                click(600,142);
            }
            return;
        }
        if (repeated)
        {
            puts("PASS repeated multi-clip motion selection and playback");
        }
        puts("PASS shared motion file dialog and playback");
        ++round;
        if (limit && round < strtoul(limit,NULL,10))
        {
            /* EN: Exercise Open on the same live viewer, with the old pose still visible.
             * RU: Снова открыть файл в том же просмотрщике с видимой предыдущей позой. */
            prior = viewport(renderer,0);
            changes = 0;
            repeated = 0;
            saw_loading = 0;
            step = 3;
            click(248,142);
            return;
        }
        close_native_window(renderer);
        break;
    default:
        return;
    }
    ++step;
}


/* EN: Observe a finished SDL frame on the display owner.
 * RU: Наблюдать готовый SDL-кадр в потоке владельца. */
void SDLCALL __wrap_SDL_RenderPresent(SDL_Renderer *renderer)
{
    motion(renderer);
    __real_SDL_RenderPresent(renderer);
}
